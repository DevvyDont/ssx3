#include "common.h"
#include "online/onlineevent.h"
#include "render/font.h"
#include "fe/debuglobbymenus.h"
#include "fe/debugfe.h"
#include "fe/screenkeyboard.h"
#include "fe/feinput.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "be/beintplayer.h"
#include "input/input.h"
#include "online/usbkeyboard.h"
#include "be/beintnetwork.h"
#include "fe/ovstate.h"
#include "ui/uivector.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("fe/feinput", cFEInput_getState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
bool cInput_getState(cInput*, int) __asm__("cInput_getState__FPvi");

/**
 * Reads one of the eight front-end input states: maps @p k 0-7 to input ids 0x72-0x79 for cInput_getState(mpInput).
 *
 * Any other @p k reads id 0.
 *
 * @param k  the state index, 0-7 (On Tour char state)
 * @return whether that input state is on
 */
bool cFEInput::getState(char k) const
{
    int id = 0;
    switch (k) {
    case kUp1: id = 114; break;
    case kDown1: id = 115; break;
    case kLeft1: id = 116; break;
    case kRight1: id = 117; break;
    case kUp2: id = 118; break;
    case kDown2: id = 119; break;
    case kLeft2: id = 120; break;
    case kRight2: id = 121; break;
    }
    return cInput_getState(mpInput, id);
}
#endif

// PORT: the real function is C++ cInput_getState(void* self, int) (input/input; On Tour's cInput::getState returns
// bool); these thunks pass an int handle.

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isStart__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's start state is active: cInput_getState(mpInput, 0x70).
 *
 * @return whether the state is active
 */
bool cFEInput::isStart() const
{
    return cInput_getState(mpInput, 0x70);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isSelect__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's select state is active: cInput_getState(mpInput, 0x71).
 *
 * @return whether the state is active
 */
bool cFEInput::isSelect() const
{
    return cInput_getState(mpInput, 113);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isNext__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's next state is active: cInput_getState(mpInput, 0x7A).
 *
 * @return whether the state is active
 */
bool cFEInput::isNext() const
{
    return cInput_getState(mpInput, 122);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isPrevious__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's previous state is active: cInput_getState(mpInput, 0x7B).
 *
 * @return whether the state is active
 */
bool cFEInput::isPrevious() const
{
    return cInput_getState(mpInput, 123);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isOption__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's option state is active: cInput_getState(mpInput, 0x7C).
 *
 * @return whether the state is active
 */
bool cFEInput::isOption() const
{
    return cInput_getState(mpInput, 0x7c);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isMisc__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's misc state is active: cInput_getState(mpInput, 0x7D).
 *
 * @return whether the state is active
 */
bool cFEInput::isMisc() const
{
    return cInput_getState(mpInput, 125);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isNextHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "next" button is held on the front-end input: cInput_getState(mpInput, 0x97).
 *
 * @return whether the state is active
 */
bool cFEInput::isNextHeld() const
{
    return cInput_getState(mpInput, 151);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isPreviousHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "previous" button is held on the front-end input: cInput_getState(mpInput, 0x98).
 *
 * @return whether the state is active
 */
bool cFEInput::isPreviousHeld() const
{
    return cInput_getState(mpInput, 152);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isOptionHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "option" button is held on the front-end input: cInput_getState(mpInput, 0x99).
 *
 * @return whether the state is active
 */
bool cFEInput::isOptionHeld() const
{
    return cInput_getState(mpInput, 153);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isMiscHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "misc" button is held on the front-end input: cInput_getState(mpInput, 0x9A).
 *
 * @return whether the state is active
 */
bool cFEInput::isMiscHeld() const
{
    return cInput_getState(mpInput, 154);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isNextReleased__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "next" button was just released on the front-end input: cInput_getState(mpInput, 0x9B).
 *
 * @return whether the state is active
 */
bool cFEInput::isNextReleased() const
{
    return cInput_getState(mpInput, 155);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isPreviousReleased__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "previous" button was just released on the front-end input: cInput_getState(mpInput, 0x9C).
 *
 * @return whether the state is active
 */
bool cFEInput::isPreviousReleased() const
{
    return cInput_getState(mpInput, 156);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isOptionReleased__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "option" button was just released on the front-end input: cInput_getState(mpInput, 0x9D).
 *
 * @return whether the state is active
 */
bool cFEInput::isOptionReleased() const
{
    return cInput_getState(mpInput, 157);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isMiscReleased__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the "misc" button was just released on the front-end input: cInput_getState(mpInput, 0x9E).
 *
 * @return whether the state is active
 */
bool cFEInput::isMiscReleased() const
{
    return cInput_getState(mpInput, 158);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isUp__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's up state is active: cInput_getState(mpInput, 0x72).
 *
 * @return whether the state is active
 */
bool cFEInput::isUp() const
{
    return cInput_getState(mpInput, 114);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isDown__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's down state is active: cInput_getState(mpInput, 0x73).
 *
 * @return whether the state is active
 */
bool cFEInput::isDown() const
{
    return cInput_getState(mpInput, 115);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isLeft__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's left state is active: cInput_getState(mpInput, 0x74).
 *
 * @return whether the state is active
 */
bool cFEInput::isLeft() const
{
    return cInput_getState(mpInput, 116);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isRight__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether right was pressed on the front-end input: cInput_getState(mpInput, 0x75), getState's index 3.
 *
 * @return whether the state is active
 */
bool cFEInput::isRight() const
{
    return cInput_getState(mpInput, 117);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isUpHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether up is held on the front-end input: cInput_getState(mpInput, 0x93).
 *
 * @return whether the state is active
 */
bool cFEInput::isUpHeld() const
{
    return cInput_getState(mpInput, 147);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isDownHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether down is held on the front-end input: cInput_getState(mpInput, 0x94).
 *
 * @return whether the state is active
 */
bool cFEInput::isDownHeld() const
{
    return cInput_getState(mpInput, 148);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isLeftHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether left is held on the front-end input: cInput_getState(mpInput, 0x95).
 *
 * @return whether the state is active
 */
bool cFEInput::isLeftHeld() const
{
    return cInput_getState(mpInput, 149);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isRightHeld__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether right is held on the front-end input: cInput_getState(mpInput, 0x96).
 *
 * @return whether the state is active
 */
bool cFEInput::isRightHeld() const
{
    return cInput_getState(mpInput, 150);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isRShift1__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's R1 state is active: cInput_getState(mpInput, 0x7E).
 *
 * @return whether the state is active
 */
bool cFEInput::isRShift1() const
{
    return cInput_getState(mpInput, 0x7e);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isRShift2__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's R2 state is active: cInput_getState(mpInput, 0x7F).
 *
 * @return whether the state is active
 */
bool cFEInput::isRShift2() const
{
    return cInput_getState(mpInput, 0x7f);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isLShift1__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's L1 state is active: cInput_getState(mpInput, 0x80).
 *
 * @return whether the state is active
 */
bool cFEInput::isLShift1() const
{
    return cInput_getState(mpInput, 0x80);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isLShift2__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input's L2 state is active: cInput_getState(mpInput, 0x81).
 *
 * @return whether the state is active
 */
bool cFEInput::isLShift2() const
{
    return cInput_getState(mpInput, 129);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isRShift1Held__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether R1 is held on the front-end input: cInput_getState(mpInput, 0x82).
 *
 * @return whether the state is active
 */
bool cFEInput::isRShift1Held() const
{
    return cInput_getState(mpInput, 130);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isRShift2Held__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether R2 is held on the front-end input: cInput_getState(mpInput, 0x83).
 *
 * @return whether the state is active
 */
bool cFEInput::isRShift2Held() const
{
    return cInput_getState(mpInput, 131);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isLShift1Held__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether L1 is held on the front-end input: cInput_getState(mpInput, 0x84).
 *
 * @return whether the state is active
 */
bool cFEInput::isLShift1Held() const
{
    return cInput_getState(mpInput, 132);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isLShift2Held__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether L2 is held on the front-end input: cInput_getState(mpInput, 0x85).
 *
 * @return whether the state is active
 */
bool cFEInput::isLShift2Held() const
{
    return cInput_getState(mpInput, 133);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isCamZoom__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the camera-zoom control is active on the front-end input: cInput_getState(mpInput, 0x90).
 *
 * @return whether the state is active
 */
bool cFEInput::isCamZoom() const
{
    return cInput_getState(mpInput, 144);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isCamPan__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the camera-pan control is active on the front-end input: cInput_getState(mpInput, 0x92).
 *
 * @return whether the state is active
 */
bool cFEInput::isCamPan() const
{
    return cInput_getState(mpInput, 146);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isCamRotate__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the camera-rotate control is active on the front-end input: cInput_getState(mpInput, 0x91).
 *
 * @return whether the state is active
 */
bool cFEInput::isCamRotate() const
{
    return cInput_getState(mpInput, 145);
}
#endif


//100%
INCLUDE_ASM("fe/feinput", cFEInput_getCamZoom__FPv);
#ifdef SKIP_ASM
/**
 * Returns the camera-zoom control's analogue value: cInput_getValue(mpInput, 0x90).
 *
 * @return cInput_getValue's result, the control's analogue value
 */
float cFEInput::getCamZoom() const
{
    return mpInput->getValue(144);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_getCamPan__FPv);
#ifdef SKIP_ASM
/**
 * Returns the camera-pan control's analogue value: cInput_getValue(mpInput, 0x92).
 *
 * @return cInput_getValue's result, the control's analogue value
 */
float cFEInput::getCamPan() const
{
    return mpInput->getValue(146);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_getCamRotate__FPv);
#ifdef SKIP_ASM
/**
 * Returns the camera-rotate control's analogue value: cInput_getValue(mpInput, 0x91).
 *
 * @return cInput_getValue's result, the control's analogue value
 */
float cFEInput::getCamRotate() const
{
    return mpInput->getValue(145);
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_keyPressed);
#ifdef SKIP_ASM
/**
 * Tells whether any front-end button is down on this input's pad.
 *
 * Checks cInput_getState on the pad input (+0x18) for states 0x71..0x7D and 0x90..0x92.
 *
 * @return 1 when one of them is active, otherwise 0
 */
bool cFEInput::keyPressed() const
{
    int pressed = 0;
    if (cInput_getState(mpInput, 114) || cInput_getState(mpInput, 115) ||
        cInput_getState(mpInput, 116) || cInput_getState(mpInput, 117) ||
        cInput_getState(mpInput, 118) || cInput_getState(mpInput, 119) ||
        cInput_getState(mpInput, 0x78) || cInput_getState(mpInput, 121) ||
        cInput_getState(mpInput, 122) || cInput_getState(mpInput, 123) ||
        cInput_getState(mpInput, 125) || cInput_getState(mpInput, 0x7C) ||
        cInput_getState(mpInput, 144) || cInput_getState(mpInput, 146) ||
        cInput_getState(mpInput, 145) || cInput_getState(mpInput, 113))
        pressed = 1;
    return pressed;
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_setPadNum);
#ifdef SKIP_ASM
/**
 * Binds this front-end input to a controller pad.
 *
 * Stores @p idx (+0x4) and SSXApp's cInput for that pad (SSXApp +0xB0 + 4 * idx) in the input pointer (+0x18).
 *
 * @param idx  the pad number
 */
void cFEInput::setPadNum(unsigned char idx)
{
    int controllerInput = (int)SSXApp->Inputs[idx];
    mPadNum = idx;
    mpInput = (cInput*)controllerInput;
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_isActive);
#ifdef SKIP_ASM
/**
 * Tells whether the front-end input has a controller that is connected.
 *
 * @return true when the controller pointer (+0x18) and its device are set
 */
bool cFEInput::isActive()
{
    void* input = mpInput;
    if (input != 0) {
        return **(int**)input != 0;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feinput", cFEInput_update);
#ifdef SKIP_ASM
/**
 * Polls the USB keyboard for the front-end input, once per update.
 *
 * Clears the key-ready word (+0xC, On Tour mbKeyReady). When a keyboard is connected (Keyboard), zeroes the virtual
 * key (+0x10, miVKey) and the ASCII key (+0x14, miAsciiKey) and asks cUsbKeyboard_readKey(keyboard, 0, &vkey, &ascii) for a
 * key press; when it returns one, key-ready becomes 1. cFEInput_getKeyReady, cFEInput_getVKey and cFEInput_getAsciiKey
 * return the results. The last virtual of cFEInput; On Tour's PSP version is empty.
 */
void cFEInput::update()
{
    mbKeyReady = 0;
    if (Keyboard != 0) {
        miAsciiKey = 0;
        miVKey = 0;
        if (Keyboard->readKey(0, &miVKey, &miAsciiKey) != 0)
            mbKeyReady = 1;
    }
}
#endif
