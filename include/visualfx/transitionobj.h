#ifndef VISUALFX_TRANSITIONOBJ_H
#define VISUALFX_TRANSITIONOBJ_H
#pragma interface

// What covers the picture in a transition (visualfx/transitionman.h): a colour that fades, a rectangle that comes in
// from a side, or everything but a circle that closes. Draw's amount goes from 0 to 1. There is room for four at a
// time. docs/classes/transitions.md says where the names and offsets come from.

#include "layout.h"
#include "vtable.h"
#include "ui/uithing.h" // tARGB (4-byte aligned on the PS2)

// Which way a wipe goes.
enum eTransitionHorizontal { kHTransitionLeft = -1, kHTransitionNone = 0, kHTransitionRight = 1 };
enum eTransitionVertical { kVTransitionUp = -1, kVTransitionNone = 0, kVTransitionDown = 1 };

struct cTransitionObj {

    cTransitionObj();
    virtual ~cTransitionObj() {}                // 1 (out of line: cTransitionObj::~cTransitionObj)
    virtual void Draw(float amount) = 0;        // 2
    static void* operator new(unsigned int size);
    static void operator delete(void* memory);
    static void InitializeBuffers();

    // The memory they are made in.
    enum { kNumBuffers = 4, kBufferSize = 100 };        // (names ours)
    static int mbBufferUsed[kNumBuffers] __asm__("cTransitionObj_mbBufferUsed");
    static char mBuffer[kNumBuffers][kBufferSize] __asm__("cTransitionObj_mBuffer");
    static void* no_warnings __asm__("cTransitionObj_operator_new_no_warnings");   // what none free gives; never set
};

CHECK_SIZE(cTransitionObj, 0x4);
RETAIL_VTABLE_ALIAS("_vt$14cTransitionObj", "cTransitionObj_vtbl")

struct cFade_TObj : public cTransitionObj {
    tARGB mColour;                  // 0x04

    cFade_TObj(tARGB colour) : mColour(colour) {}
    virtual void Draw(float amount);
};

CHECK_OFFSET(cFade_TObj, mColour, 0x04);
CHECK_SIZE(cFade_TObj, 0x14);
RETAIL_VTABLE_ALIAS("_vt$10cFade_TObj", "cFade_TObj_vtbl")

struct cWipe_TObj : public cTransitionObj {
    tARGB mColour;                  // 0x04
    eTransitionHorizontal mHDir;    // 0x14 which side it comes in from
    eTransitionVertical mVDir;      // 0x18

    cWipe_TObj(tARGB colour, eTransitionHorizontal horizontalDir, eTransitionVertical verticalDir);
    virtual void Draw(float amount);
};

CHECK_OFFSET(cWipe_TObj, mColour, 0x04);
CHECK_OFFSET(cWipe_TObj, mHDir, 0x14);
CHECK_OFFSET(cWipe_TObj, mVDir, 0x18);
CHECK_SIZE(cWipe_TObj, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$10cWipe_TObj", "cWipe_TObj_vtbl")

struct cCircle_TObj : public cTransitionObj {
    tARGB mScreenColour;            // 0x04
    float mOriginX;                 // 0x14 where it closes
    float mOriginY;                 // 0x18

    enum { kNumArcPoints = 40 };        // (name ours) of the half circle that is drawn

    cCircle_TObj(tARGB screenColour);
    cCircle_TObj(tARGB screenColour, float originX, float originY);
    virtual void Draw(float amount);
};

CHECK_OFFSET(cCircle_TObj, mScreenColour, 0x04);
CHECK_OFFSET(cCircle_TObj, mOriginX, 0x14);
CHECK_OFFSET(cCircle_TObj, mOriginY, 0x18);
CHECK_SIZE(cCircle_TObj, 0x1C);
RETAIL_VTABLE_ALIAS("_vt$12cCircle_TObj", "cCircle_TObj_vtbl")

extern void* cFade_TObj_vtbl[];
extern void* cTransitionObj_vtbl[];

// Works out where the picture sits in the screen's texture (gUStart, gVStart ...), as the TV's format has it.
void FigureOutTransitionUVs();

#endif /* VISUALFX_TRANSITIONOBJ_H */
