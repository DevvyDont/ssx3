#ifndef FE_KEYBOARDPOPUP_H
#define FE_KEYBOARDPOPUP_H
#pragma interface

// cKeyboardPopup: the front end's on-screen keyboard (84 keys in 6 rows of 14, screen "Fullkeyboard"), opened by a
// cScreenPopup's text box and by the profile/lodge/trophy screens. A cUIState; its methods are in fe/fepopup.cpp.
// Retail vtable _vt$14cKeyboardPopup = cKeyboardPopup_vtbl. Created with cMemMan_alloc(0x444, "cKeyboardPopup", ...) +
// cKeyboardPopup(cUIEngine*, cUIState* parent, bool Password, unsigned char CtrlBits) = cKeyboardPopup::cKeyboardPopup; destroyed by
// cKeyboardPopup__cKeyboardPopup.
//
// Derives from cUIState (ui/uistate.h); its own members at their retail offsets. Evidence tags:
//   [R] retail's constructors: cUIState(cUIEngine*, cUIState*) = cUIState_cUIState1 (ui/uistate.cpp),
//   cKeyboardPopup::cKeyboardPopup,
//       the destructor, and the allocation size (0x444 at every site: fepopup, feasyncfile, festateriderbio, ...);
//   [P] the July 2003 preview's inline accessors, carried to retail by tools/layout_xlate.py;
//   [U] how matched retail code uses the field (UI object names are strings read from the retail ELF);
//   [O] SSX On Tour's DWARF (class cListNode / cUIState / cKeyboardPopup, size 0x234 there): the same members in the
//       same order. On Tour's bools are 1 byte; retail's are words (bool is 4 bytes in this compiler), which is the
//       whole difference: every retail field below falls where On Tour's order puts it with 4-byte bools, and the
//       last one ends exactly at retail's 0x444.
// Vectors are EA's t3Vector (3 floats, 4-aligned), written as float arrays because fe/fepopup.cpp defines its own
// t3Vector.

#include "layout.h"
#include "vtable.h"
#include "bx/bxstring.h"
#include "bx/math3d.h"
#include "ui/uistate.h"
#include "libc.h"

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;
struct cUIVector;

struct cUIText;

// EA's keyboard enums (On Tour, names and values). [O] enum eScreenFullKeyboard: the 84 keys of "Fullkeyboard" in 6
// rows of 14 (cKeyboardPopup::miCurrentKey, setIncludeKey's key). [U] retail fits: cKeyboardPopup::getObjName names
// the widgets "back" (27), "caps" (42), "Lshift" (56), "clear" (70), "arrLeft" (76), "arrRight" (83), "tab" (28),
// "enter" (55), "arrUp" (69), "arrDown" (79) and "space" (75); keys 4..13 are the quick-message keys (Q1..Q10) and
// key 0x1D the constructor's first key (eKeyboard_Q).
enum eScreenFullKeyboard {
    eKeyboard_ESC = 0, eKeyboard_DUMMY00 = 1, eKeyboard_DUMMY01 = 2, eKeyboard_DUMMY02 = 3,
    eKeyboard_Q1 = 4, eKeyboard_Q2 = 5, eKeyboard_Q3 = 6, eKeyboard_Q4 = 7, eKeyboard_Q5 = 8, eKeyboard_Q6 = 9,
    eKeyboard_Q7 = 10, eKeyboard_Q8 = 11, eKeyboard_Q9 = 12, eKeyboard_Q10 = 13,
    eKeyboard_TILDA = 14, eKeyboard_1 = 15, eKeyboard_2 = 16, eKeyboard_3 = 17, eKeyboard_4 = 18, eKeyboard_5 = 19,
    eKeyboard_6 = 20, eKeyboard_7 = 21, eKeyboard_8 = 22, eKeyboard_9 = 23, eKeyboard_0 = 24, eKeyboard_MINUS = 25,
    eKeyboard_EQUALS = 26, eKeyboard_BACKSPACE = 27,
    eKeyboard_TAB = 28, eKeyboard_Q = 29, eKeyboard_W = 30, eKeyboard_E = 31, eKeyboard_R = 32, eKeyboard_T = 33,
    eKeyboard_Y = 34, eKeyboard_U = 35, eKeyboard_I = 36, eKeyboard_O = 37, eKeyboard_P = 38, eKeyboard_OPEN = 39,
    eKeyboard_CLOSE = 40, eKeyboard_BACKSLASH = 41,
    eKeyboard_CAPS = 42, eKeyboard_A = 43, eKeyboard_S = 44, eKeyboard_D = 45, eKeyboard_F = 46, eKeyboard_G = 47,
    eKeyboard_H = 48, eKeyboard_J = 49, eKeyboard_K = 50, eKeyboard_L = 51, eKeyboard_SEMI = 52, eKeyboard_APOS = 53,
    eKeyboard_DUMMY30 = 54, eKeyboard_ENTER = 55,
    eKeyboard_LSHIFT = 56, eKeyboard_Z = 57, eKeyboard_X = 58, eKeyboard_C = 59, eKeyboard_V = 60, eKeyboard_B = 61,
    eKeyboard_N = 62, eKeyboard_M = 63, eKeyboard_COMA = 64, eKeyboard_PERIOD = 65, eKeyboard_FORWARDSLASH = 66,
    eKeyboard_DUMMY40 = 67, eKeyboard_DUMMY41 = 68, eKeyboard_UARROW = 69,
    eKeyboard_CLEAR = 70, eKeyboard_DUMMY50 = 71, eKeyboard_DUMMY51 = 72, eKeyboard_DUMMY52 = 73,
    eKeyboard_DUMMY53 = 74, eKeyboard_SPACE = 75, eKeyboard_LARROW = 76, eKeyboard_DUMMY54 = 77,
    eKeyboard_DUMMY55 = 78, eKeyboard_DARROW = 79, eKeyboard_DUMMY56 = 80, eKeyboard_DUMMY57 = 81,
    eKeyboard_DUMMY58 = 82, eKeyboard_RARROW = 83,
    eKeyboard_Count = 84
};

// [O] enum eKeyboardType (cKeyboardPopup::meType); [U] cKeyboardPopup::onGainTransition shows mpBackRegular,
// mpBackCompact or mpBackExpand and plays the "regular", "compact" or "expanded" label by it; the compact keyboard
// hides the ESC and quick-message keys (cKeyboardPopup::SetNameForKey, cKeyboardPopup::redrawScreen).
enum eKeyboardType {
    eKeyboardType_Regular = 0,
    eKeyboardType_Compact = 1,
    eKeyboardType_Extended = 2
};

// [O] enum eKeyStateType: which key set setIncludeKey changes (mbRegular, mbAlternate or both) and
// cKeyboardPopup::meSkipState; [U] cKeyboardPopup::setIncludeKey writes mbRegular for Reg / Both and mbAlternate for
// Alt / Both.
enum eKeyStateType {
    eKeyStateType_Reg = 0,
    eKeyStateType_Alt = 1,
    eKeyStateType_Both = 2
};

// [O] enum eMovementDirection (cKeyboardPopup::meLastDirection).
enum eMovementDirection {
    eMovementDirection_Up = 0,
    eMovementDirection_Down = 1,
    eMovementDirection_Left = 2,
    eMovementDirection_Right = 3
};

struct cKeyboardPopup : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] _vt$14cKeyboardPopup cKeyboardPopup_vtbl (cKeyboardPopup::cKeyboardPopup, destructor)
    // cKeyboardPopup's notes on cUIState's fields:
    //   mpEngine: [U] state stack at mpEngine + 0x18
    //   mCtrlBits: [R] cKeyboardPopup::cKeyboardPopup stores its CtrlBits argument (sb)
    //   mpParentState: [U] receives onWidgetEvent (slot 19), handleEvent (slot 24) and onUpdate (slot 12) calls
    //   mpScreen: [R] ctor zeroes it; [U] cKeyboardPopup::onCreateScreen stores "Fullkeyboard"
    // --- cKeyboardPopup
    cUIVector* mpBackCompact;       // 0x048 [O]; [R] ctor zeroes; [U] widget "back_com", shown for keyboard type 1 ("compact")
    cUIVector* mpBackRegular;       // 0x04C [O]; [R] ctor zeroes; [U] widget "back_reg", shown for type 0 ("regular")
    cUIVector* mpBackExpand;        // 0x050 [O]; [R] ctor zeroes; [U] widget "back_exp", shown for type 2 ("expanded")
    int mbClearOnFirst;             // 0x054 [O]; [R] ctor zeroes; [U] cKeyboardPopup::pressKey presses "clear" (key 70)
                                    //       before the first key, then resets it
    int mbDisableForFirst;          // 0x058 [O]; [R] ctor zeroes; [U] when set the space key (75) is enabled only once
                                    //       the text is non-empty (setInputText, pressKey, cKeyboardPopup::fillSelectableKeys)
    int mbAcceptText;               // 0x05C [O]; [R] ctor zeroes; [U] pressKey sets it on the accept key (55)
    int miMaxCharacters;            // 0x060 [P] getMaxCharacters (preview 0x44, seen); [R] ctor 0x3F; [U] setMaxCharacters
                                    //       (cKeyboardPopup::setMaxCharacters) clamps to 0..0x3F
    int miMinCharacters;            // 0x064 [O]; [R] ctor zeroes; [U] setMinCharacters (cKeyboardPopup::setMinCharacters); the accept key is
                                    //       disabled while the text is shorter
    int mbCapsOn;                   // 0x068 [O]; [R] ctor 1 (or bit 1 of Keyboard + 0x88); [U] key 42 toggles it
    bool mbShiftOn;                 // 0x06C [O] bool; [R] ctor zeroes; [U] key 56 toggles it, other keys clear it
    int mbPassword;                 // 0x070 [O]; [R] the ctor's Password argument; [U] updateEdit shows mszPasswordString
    char mszEditString[64];         // 0x074 [O]; [R] ctor stores 0 in byte 0; [U] setInputText strcpy, key 70 clears 0x40
    char mszViewableString[64];     // 0x0B4 [O]; [U] cKeyboardPopup::updateViewable strncpy's the visible part into it
    char mszPasswordString[64];     // 0x0F4 [O]; [U] cKeyboardPopup::setPasswordText fills it with '*'
    int miCursorPos;                // 0x134 [P] cursorRight (preview 0x128 -> retail 0x134, seen); [U] setInputText = strlen
    int miViewableStartIndex;       // 0x138 [O]; [U] updateViewable
    int miViewableEndIndex;         // 0x13C [O]; [U] updateViewable
    int miCurrentKey;               // 0x140 [P] getCurrentKey (preview 0x134, +0xC as for miCursorPos); [R] ctor 0x1D;
                                    //       [U] the selected key 0..83 in every kbMove* / pressKey
    int meSkipState;                // 0x144 [O] eKeyStateType; [R] ctor 2; [U] set after allowSelection in kbMove*
    int mbRegular[84];              // 0x148 [O] (On Tour: bool[84]); [U] cKeyboardPopup::setIncludeKey (modes 0/2) and
                                    //       cKeyboardPopup::allowSelection index it by key
    int mbAlternate[84];            // 0x298 [O] (On Tour: bool[84]); [U] setIncludeKey (modes 1/2), allowSelection
    t3Vector mvPosEnter;            // 0x3E8 [O]; [U] position of "EnterValue" (onGainTransition, updateCursor)
    t3Vector mvSizeEnter;           // 0x3F4 [O]; [U] size of "EnterValue" (vt slot 20)
    t3Vector mvSizeCursor;          // 0x400 [O]; [U] size of "CharacterCursor" (onGainTransition)
    t3Vector mvPosCursor;           // 0x40C [O]; [U] position of "CharacterCursor"
    int mbSetInputText;             // 0x418 [O]; [R] ctor zeroes; [U] setInputText sets it; onGainTransition re-applies
                                    //       mszEditString when set
    int mbTransistionDone;          // 0x41C [O] (EA's spelling); [R] ctor zeroes; [U] set by the first onGainTransition;
                                    //       setInputText calls updateEdit only when set
    int mbPopOnEnd;                 // 0x420 [O]; [R] ctor 1; [U] pressKey's accept key pops the state stack when set
    cBXString mszStatic;            // 0x424 [O]; [R] ctor stores the empty-string rep cBXString_EmptyString then
                                    //       cBXString::Reset, the dtor destroys it; [U] setStatic(const char*) (cKeyboardPopup::setStatic2)
    unsigned short* mpustrStatic;   // 0x428 [O]; [R] ctor zeroes, the dtor frees it; [U] cKeyboardPopup::setStatic copies
                                    //       the unicode string into it before the screen exists
    unsigned int muiStatic;         // 0x42C [O]; [R] ctor zeroes; [U] cKeyboardPopup::setStatic1 stores the string id
    int meLastDirection;            // 0x430 [O] eMovementDirection; [U] the kbMove* functions store 0..3
    int miLastKey;                  // 0x434 [O]; [R] ctor 0x2B; [U] the kbMove* functions save miCurrentKey into it
    int mbReferEventsToParent;      // 0x438 [O]; [R] ctor zeroes; [U] handleEvent (cKeyboardPopup::handleEvent) forwards to the parent
    int meType;                     // 0x43C [O] eKeyboardType; [R] ctor 1; [U] onGainTransition: 0 "regular", 1 "compact",
                                    //       2 "expanded"
    int mbCallParentsUpdate;        // 0x440 [O]; [R] ctor zeroes; [U] onUpdate (cKeyboardPopup::onUpdate) calls the parent's onUpdate

    // skipRowToBottom's start for "four rows below the cursor" (names ours). [U] cKeyboardPopup::skipRowToBottom starts
    // the search at miCurrentKey + 56 for it; the handleMovementUpFrom* functions pass it.
    enum { kSearchFromCursor = -1 };
    enum { kKeysPerRow = 14 };
    enum { kMaxTextLength = 63 };       // the buffers hold one more, the 0

    // Methods bound to their retail symbols by asm labels.
    cKeyboardPopup(cUIEngine* engine, cUIState* owner, int Password, unsigned char CtrlBits)
        __asm__("__14cKeyboardPopupP9cUIEngineP8cUIStateiUc");
    void setInputText(const char* str);
    void kbMoveLeft(bool bControllerInput);
    void kbMoveRight(bool bControllerInput);
    void kbMoveUp(bool bControllerInput);
    void kbMoveDown(bool bControllerInput);
    bool handleMovementUpFromQuickKeyRow(int bUpper);
    bool handleMovementDownFromQuickKeyRow(int bUpper);
    bool handleMovementDownFromLast(int bUpper);
    bool handleMovementUpFromNumberRow(int bUpper);
    bool handleMovementUpFromLast(int bUpper);
    bool handleMovementDownToLast(int bUpper);
    void skipRowToTop();
    void skipRowToBottom(int start);
    void moveUpRows();
    void moveDownRows();
    void pressKey(bool alreadyTyped);
    void AddAsciiEdit(char value);
    bool updateToAscii(int value);
    void AddCharacterEdit();
    void updateEdit(bool bDropFromRight);
    void updateViewable(bool bDropFromRight);
    void updateCursor();
    void setPasswordText(char* str);
    void setStatic2(const char* str);
    void setStatic(const unsigned short* str);
    void setStatic1(unsigned int id);
    void setMaxCharacters(int iMaxCharacters);
    void setMinCharacters(int iMinCharacters);
    bool getObjName(int key, char* out, bool background);
    void redrawScreen();
    void SetNameForKey(cUIText* text, int key);
    void fillSelectableKeys();
    void setIncludeKey(int key, int bIncludeKey, eKeyStateType mode);
    void setIncludeSpace(int included) __asm__("cKeyboardPopup_setIncludeSpace");
    void setIncludeTab(int included) __asm__("cKeyboardPopup_setIncludeTab");
    void setIncludeUp(int included) __asm__("cKeyboardPopup_setIncludeUp");
    void setIncludeDown(int included) __asm__("cKeyboardPopup_setIncludeDown");
    void setIncludeBackslash(int included) __asm__("cKeyboardPopup_setIncludeBackslash");
    void setIncludeQuestionMark(int included) __asm__("cKeyboardPopup_setIncludeQuestionMark");
    void setDisableShiftNumbers(bool bDisable);
    void setIncludeQuickKeyRow(bool included);
    void setScale(cUIText* text);
    void checkAndFixConflict();
    int allowSelection(int key, int* inOtherCase);
    void handleQuickKeyPress(int key);
    cKeyboardPopup() : cUIState(0, 0), miMaxCharacters(0x3F) {}
    int getCurrentKey() { return (miCurrentKey); }
    void setCurrentKey(eScreenFullKeyboard currentKey) { miCurrentKey = currentKey; }
    void setKeyboardType(int keyboardType) { meType = keyboardType; }
    int getKeyboardType() { return (meType); }
    int getPopOnEnd() { return (mbPopOnEnd); }
    void setPopOnEnd(bool popOnEnd) { mbPopOnEnd = popOnEnd; }
    void setPassword(bool password) { mbPassword = password; }
    void setClearOnFirstCharacter(bool clearOnFirst) { mbClearOnFirst = clearOnFirst; }
    void setDisableSpaceForFirst(bool disableForFirst) { mbDisableForFirst = disableForFirst; }
    int getMinCharacters() { return (miMinCharacters); }
    char* getInputText() __asm__("cKeyboardPopup_getInputText");
    int getInputTextLength() __asm__("cKeyboardPopup_getInputTextLength");
    int getMaxCharacters() { return (miMaxCharacters); }
    void setReferEventsToParent(int referEvents) { mbReferEventsToParent = referEvents; }
    int getReferEventsToParent() { return (mbReferEventsToParent); }
    void setCallParentsUpdate(int callParentUpdate) { mbCallParentsUpdate = callParentUpdate; }
    int isAcceptText() { return (mbAcceptText); }
    void cursorRight()
    {
        int temp_3;

        temp_3 = miCursorPos;
        if (temp_3 < (miMaxCharacters - 1)) {
            miCursorPos = (int) (temp_3 + 1);
        }
    }
    void cursorLeft()
    {
        int temp_2;

        temp_2 = miCursorPos;
        if (temp_2 > 0) {
            miCursorPos = (int) (temp_2 - 1);
        }
    }
    virtual ~cKeyboardPopup();   // g++'s own symbol _$_14cKeyboardPopup (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual void onWidgetCreate(cUIThing* widget);
    virtual bool onGainTransition(bool first);
    virtual bool onInputBegin(cUIInput* ev);
    virtual int handleEvent(int msg, void* pParam);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event);
    virtual void onGainFocus(cUIState* pPrevState);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual bool onLoseTransition() { return true; }

    static signed char m_AltValues[] __asm__("cKeyboardPopup_m_AltValues");
    static signed char m_KeyValues[] __asm__("cKeyboardPopup_m_KeyValues");
};

inline char* cKeyboardPopup::getInputText() { return mszEditString; }
inline int cKeyboardPopup::getInputTextLength() { return strlen(mszEditString); }
inline void cKeyboardPopup::setIncludeSpace(int included) { setIncludeKey(eKeyboard_SPACE, included, eKeyStateType_Both); }
inline void cKeyboardPopup::setIncludeTab(int included) { setIncludeKey(eKeyboard_TAB, included, eKeyStateType_Both); }
inline void cKeyboardPopup::setIncludeUp(int included) { setIncludeKey(eKeyboard_UARROW, included, eKeyStateType_Both); }
inline void cKeyboardPopup::setIncludeDown(int included)
{
    setIncludeKey(eKeyboard_DARROW, included, eKeyStateType_Both);
}
inline void cKeyboardPopup::setIncludeBackslash(int included)
{
    setIncludeKey(eKeyboard_BACKSLASH, included, eKeyStateType_Both);
}
inline void cKeyboardPopup::setIncludeQuestionMark(int included)
{
    setIncludeKey(eKeyboard_FORWARDSLASH, included, eKeyStateType_Both);
}

CHECK_OFFSET(cKeyboardPopup, mpBackCompact, 0x48);
CHECK_OFFSET(cKeyboardPopup, mpBackRegular, 0x4C);
CHECK_OFFSET(cKeyboardPopup, mpBackExpand, 0x50);
CHECK_OFFSET(cKeyboardPopup, mbClearOnFirst, 0x54);
CHECK_OFFSET(cKeyboardPopup, mbDisableForFirst, 0x58);
CHECK_OFFSET(cKeyboardPopup, mbAcceptText, 0x5C);
CHECK_OFFSET(cKeyboardPopup, miMaxCharacters, 0x60);
CHECK_OFFSET(cKeyboardPopup, miMinCharacters, 0x64);
CHECK_OFFSET(cKeyboardPopup, mbCapsOn, 0x68);
CHECK_OFFSET(cKeyboardPopup, mbShiftOn, 0x6C);
CHECK_OFFSET(cKeyboardPopup, mbPassword, 0x70);
CHECK_OFFSET(cKeyboardPopup, mszEditString, 0x74);
CHECK_OFFSET(cKeyboardPopup, mszViewableString, 0xB4);
CHECK_OFFSET(cKeyboardPopup, mszPasswordString, 0xF4);
CHECK_OFFSET(cKeyboardPopup, miCursorPos, 0x134);
CHECK_OFFSET(cKeyboardPopup, miViewableStartIndex, 0x138);
CHECK_OFFSET(cKeyboardPopup, miViewableEndIndex, 0x13C);
CHECK_OFFSET(cKeyboardPopup, miCurrentKey, 0x140);
CHECK_OFFSET(cKeyboardPopup, meSkipState, 0x144);
CHECK_OFFSET(cKeyboardPopup, mbRegular, 0x148);
CHECK_OFFSET(cKeyboardPopup, mbAlternate, 0x298);
CHECK_OFFSET(cKeyboardPopup, mvPosEnter, 0x3E8);
CHECK_OFFSET(cKeyboardPopup, mvSizeEnter, 0x3F4);
CHECK_OFFSET(cKeyboardPopup, mvSizeCursor, 0x400);
CHECK_OFFSET(cKeyboardPopup, mvPosCursor, 0x40C);
CHECK_OFFSET(cKeyboardPopup, mbSetInputText, 0x418);
CHECK_OFFSET(cKeyboardPopup, mbTransistionDone, 0x41C);
CHECK_OFFSET(cKeyboardPopup, mbPopOnEnd, 0x420);
CHECK_OFFSET(cKeyboardPopup, mszStatic, 0x424);
CHECK_OFFSET(cKeyboardPopup, mpustrStatic, 0x428);
CHECK_OFFSET(cKeyboardPopup, muiStatic, 0x42C);
CHECK_OFFSET(cKeyboardPopup, meLastDirection, 0x430);
CHECK_OFFSET(cKeyboardPopup, miLastKey, 0x434);
CHECK_OFFSET(cKeyboardPopup, mbReferEventsToParent, 0x438);
CHECK_OFFSET(cKeyboardPopup, meType, 0x43C);
CHECK_OFFSET(cKeyboardPopup, mbCallParentsUpdate, 0x440);
CHECK_SIZE(cKeyboardPopup, 0x444);
RETAIL_VTABLE_ALIAS("_vt$14cKeyboardPopup", "cKeyboardPopup_vtbl")

#endif /* FE_KEYBOARDPOPUP_H */
