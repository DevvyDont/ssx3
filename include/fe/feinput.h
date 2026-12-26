#ifndef FE_FEINPUT_H
#define FE_FEINPUT_H
#pragma interface

// cFEInput: the front end's cUIInput (ui/uiinput.h): reads the controlling pad through a cInput each frame and keeps
// whether a key is ready, the virtual key and the ASCII key for the UI engine. Methods in fe/feinput and
// main/all_in_one_main (constructor, destructor, update, the getters, the camera queries); the load screens build the
// same object inline.
//
// Size 0x1C (On Tour's is the same). A FLAT layout, like main/game.h: the cUIInput part is written out inline (keep it
// in step with ui/uiinput.h). Member names are EA's, from SSX On Tour's PSP DWARF ([O]); [R] the retail constructor
// cFEInput_cFEInput; [U] how retail code uses the field.

#include "layout.h"
#include "bool32.h"
#include "vtable.h"
#include "ui/uiinput.h"
#include "bx/memman.h"

struct cInput;

struct cFEInput : public cUIInput {
    // cUIInput (ui/uiinput.h, 0xC): the vptr at 0x08:
    //   [R] ctor = cFEInput_vtbl
    // cFEInput's notes on cUIInput's fields:
    //   mPadNum: [R] ctor = 0; [U] setPadNum
    // --- cFEInput
    bool32 mbKeyReady;                // 0x0C [O] (bool there); [R] ctor = 0; [U] getKeyReady, update
    int miVKey;                     // 0x10 [O]; [R] ctor = 0; [U] getVKey, update
    int miAsciiKey;                 // 0x14 [O]; [R] ctor = 0; [U] getAsciiKey, update
    cInput* mpInput;                // 0x18 [O]; [R] ctor = 0; [U] update, the camera queries

    // Methods bound to their retail symbols by asm labels.
    cFEInput() RETAIL_CTOR_NAME("cFEInput_cFEInput");
    cInput* getInput() { return mpInput; }
    virtual ~cFEInput() {}
    virtual bool isActive();
    virtual bool getState(char k) const;
    virtual int getAsciiKey() const { return (miAsciiKey); }
    virtual bool keyPressed() const;
    virtual void update();
    virtual int getVKey() const { return (miVKey); }
    virtual bool isStart() const;
    virtual bool isSelect() const;
    virtual bool isNext() const;
    virtual bool isPrevious() const;
    virtual bool isOption() const;
    virtual bool isMisc() const;
    virtual bool isNextHeld() const;
    virtual bool isPreviousHeld() const;
    virtual bool isOptionHeld() const;
    virtual bool isMiscHeld() const;
    virtual bool isNextReleased() const;
    virtual bool isPreviousReleased() const;
    virtual bool isOptionReleased() const;
    virtual bool isMiscReleased() const;
    virtual bool isUp() const;
    virtual bool isDown() const;
    virtual bool isLeft() const;
    virtual bool isRight() const;
    virtual bool isUpHeld() const;
    virtual bool isDownHeld() const;
    virtual bool isLeftHeld() const;
    virtual bool isRightHeld() const;
    virtual bool isRShift1() const;
    virtual bool isRShift2() const;
    virtual bool isLShift1() const;
    virtual bool isLShift2() const;
    virtual bool isRShift1Held() const;
    virtual bool isRShift2Held() const;
    virtual bool isLShift1Held() const;
    virtual bool isLShift2Held() const;
    virtual bool isCamZoom() const;
    virtual bool isCamPan() const;
    virtual bool isCamRotate() const;
    virtual float getCamZoom() const;
    virtual float getCamPan() const;
    virtual float getCamRotate() const;
    virtual void setPadNum(unsigned char idx);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual bool getKeyReady() const __asm__("cFEInput_getKeyReady");
};

inline bool cFEInput::getKeyReady() const { return mbKeyReady; }


inline cFEInput::cFEInput()
{
    mPadNum = 0;
    mpInput = 0;
    mbKeyReady = 0;
    miVKey = 0;
    miAsciiKey = 0;
}

CHECK_OFFSET(cFEInput, mbKeyReady, 0x0C);
CHECK_OFFSET(cFEInput, mpInput, 0x18);
CHECK_SIZE(cFEInput, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$8cFEInput", "cFEInput_vtbl")

extern void* cFEInput_vtbl[];

#endif
