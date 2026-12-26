#ifndef UI_UIINPUT_H
#define UI_UIINPUT_H
#pragma interface

// cUIInput: the UI engine's input interface (EA's UI library; cUIEngine::mpInput). The base class keeps the last key
// and the controlling pad; the game's front end derives cFEInput (fe/feinput.h), which reads the pad. Most of the
// virtuals (getKeyReady, getVKey, getAsciiKey, isStart, the camera queries ...) are stubs in the base. Methods in
// fe/fepopupmisc and main/all_in_one_main.
//
// Size 0xC (On Tour's is the same). A FLAT layout, like main/game.h. Member names are EA's, from SSX On Tour's PSP
// DWARF ([O]); [U] how retail code uses the field. The vtable pointer is g++ 2.95's, after the members.

#include "layout.h"
#include "vtable.h"

#include "ui/virtualkey.h"         // tUIVirtualKey

struct cUIInput {
    // The UI input states (getState's argument). [O] On Tour's anonymous enum in cUIInput, names and values; its
    // cFEInput::getState switches over the same eight states (kIS_UIUp .. kIS_UIRight2); [U] retail's
    // cFEInput::getState maps 0-7 to its input ids 114-121.
    enum { kUp1 = 0, kDown1 = 1, kLeft1 = 2, kRight1 = 3, kUp2 = 4, kDown2 = 5, kLeft2 = 6, kRight2 = 7 };
    int mKey;                       // 0x0 [O]; [U] cUIInput::setKey
    unsigned char mPadNum;          // 0x4 [O]; [U] cUIInput::setPadNum
    char unk_5[0x3];                // 0x5 padding
    // 0x8: the vptr. [U] the destructor restores cUIInput's vtable. Slots: [R] cUIInput_vtbl's 46 entries; [O] On Tour's
    //   virtuals, same names and order (setPadNum's unsigned char too: retail callers pass the pad number as a byte).
    // 1; inline and empty: cFEInput's destructor inlines it (retail's out-of-line copy cUIInput::~cUIInput stays a
    // C function)
    virtual ~cUIInput() {}
    virtual bool getState(char) const { return false; }                    // 2
    virtual bool isStart() const { return false; }                               // 3
    virtual bool isSelect() const { return false; }                              // 4
    virtual bool isNext() const { return false; }                                // 5
    virtual bool isPrevious() const { return false; }                            // 6
    virtual bool isOption() const { return false; }                              // 7
    virtual bool isMisc() const { return false; }                                // 8
    virtual bool isNextHeld() const { return false; }                            // 9
    virtual bool isPreviousHeld() const { return false; }                        // 10
    virtual bool isOptionHeld() const { return false; }                          // 11
    virtual bool isMiscHeld() const { return false; }                            // 12
    virtual bool isNextReleased() const { return false; }                        // 13
    virtual bool isPreviousReleased() const { return false; }                    // 14
    virtual bool isOptionReleased() const { return false; }                      // 15
    virtual bool isMiscReleased() const { return false; }                        // 16
    virtual bool isUp() const { return false; }                                  // 17
    virtual bool isDown() const { return false; }                                // 18
    virtual bool isLeft() const { return false; }                                // 19
    virtual bool isRight() const { return false; }                               // 20
    virtual bool isUpHeld() const { return false; }                              // 21
    virtual bool isDownHeld() const { return false; }                            // 22
    virtual bool isLeftHeld() const { return false; }                            // 23
    virtual bool isRightHeld() const { return false; }                           // 24
    virtual bool isRShift1() const { return false; }                             // 25
    virtual bool isRShift2() const { return false; }                             // 26
    virtual bool isLShift1() const { return false; }                             // 27
    virtual bool isLShift2() const { return false; }                             // 28
    virtual bool isRShift1Held() const { return false; }                         // 29
    virtual bool isRShift2Held() const { return false; }                         // 30
    virtual bool isLShift1Held() const { return false; }                         // 31
    virtual bool isLShift2Held() const { return false; }                         // 32
    virtual bool isCamZoom() const { return false; }                             // 33
    virtual bool isCamPan() const { return false; }                              // 34
    virtual bool isCamRotate() const { return false; }                           // 35
    virtual float getCamZoom() const { return 0.0f; }                           // 36
    virtual float getCamPan() const { return 0.0f; }                            // 37
    virtual float getCamRotate() const { return 0.0f; }                         // 38
    virtual void setKey(int key) { mKey = key; }                                       // 39
    virtual bool keyPressed() const { return false; }                            // 40
    virtual bool getKeyReady() const { return false; }                           // 41
    virtual int getVKey() const { return 0; }                                // 42
    virtual int getAsciiKey() const { return 0; }                            // 43
    virtual void setPadNum(unsigned char val) { mPadNum = val; } // 44
    virtual bool isActive() { return false; }                                    // 45
    virtual void update() {}                                      // 46
};

CHECK_OFFSET(cUIInput, mPadNum, 0x4);
CHECK_SIZE(cUIInput, 0xC);
RETAIL_VTABLE_ALIAS("_vt$8cUIInput", "cUIInput_vtbl")

extern void* cUIInput_vtbl[];

#endif
