#ifndef AI_RIDERANIM_H
#define AI_RIDERANIM_H
#pragma interface

// cRiderAnim: the rider's animation player with the game rules attached. It derives from cRiderAnimBase (the six
// sequencers) and implements its virtual update / expire rules (cRiderAnim_updateRule dispatches on the animation's
// update rule to onUpdateFWD .. onUpdateASYNC_BP_PIVOT, cRiderAnim_expireRule on the expire rule to onExpireNOP ..
// onExpireBLENDTO_GEAR_CYC), maps AI animation ids to game animation data (mapAIDToGAD) and fires the animation sound
// events. It is linked either to an in-game rider (linkToRider) or to a front-end rider (linkToFERider). EA's source:
// d:/ssx/code/source/ai/rideranim.cpp (preview assert path); retail keeps its methods in ai/rideranim
// (0x001036A0 updateRule ... 0x00104DE0 readFromReplayFrame) and the ctor / dtor in ai/control/handplantcontrol.
//
// Size 0x70: [R] cRider_loadRider allocates it with cMemMan_alloc(0x70, "RiderAnim") (D_004579B0), then
// cRiderAnimBase_cRiderAnimBase, the cRiderAnim vtable at 0x58 and zeroes 0x60 / 0x64 (the same steps as
// cRiderAnim_cRiderAnim); cFERider_compileModel allocates 0x70 too (new cRiderAnim). [O] On Tour's cRiderAnim is 0x80
// (its cRiderAnimBase is 0x10 bigger: 0x70), with Rider / FERider right after the base, at 0x70 / 0x74.
// Base: cRiderAnimBase (animation/rideranimbase.h, 0x60); the class adds no virtuals of its own beyond the base's
// slots, so the base's vptr at 0x58 is the only one (cRiderAnim_vtbl 0x00458458: slot 1 the destructor, 2 updateRule,
// 3 expireRule, 4 mapAIDToGAD).
//
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table). Its
// constructor is inline (cFERider_compileModel inlines it); the out-of-line copy cRiderAnim_cRiderAnim
// (ai/control/handplantcontrol) is written as a C function.
// Tags: [P] the July 2003 preview's inline accessors; [R] retail's construction (above) and cRiderAnimBase_reset;
// [U] how retail code uses the field; [O] SSX On Tour's DWARF.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "animation/rideranimbase.h" /* tPose */

struct cAnimSequencer;
struct cAnimModel;
struct cRider;
struct cFERider;

struct cAnimSequence;
struct cBxReplayFrame;
struct cReplayFramePtr;

struct cRiderAnim : cRiderAnimBase {
    // inherited from cRiderAnimBase (animation/rideranimbase.h, 0x000-0x05F): CurrentAnimID ([U] cRiderAnim_expireRule
    // stores the expire handler's result in [sequencer index]), IsFlipped, FrameRateFactor, GraftMask,
    // OrientationOffset, Sequencer ([U] cRiderAnim_writeToReplayFrame / readFromReplayFrame walk the 6; expireRule's
    // sequencer index is (pSeqr - Sequencer)), AnimModel ([U] cRiderAnim_linkToRider copies Rider->mAnimModel (+0x780),
    // linkToFERider FERider's +0x8, cFERider::mpAnimModel), the vptr (0x058: [R] the ctor stores cRiderAnim_vtbl)
    cRider* Rider;                  // 0x060 [O] (0x70 in On Tour); [R] the ctor stores 0; [U] cRiderAnim_linkToRider
                                    //       sets it, linkToFERider clears it; the onUpdateASYNC_* rules read the
                                    //       rider's state through it (+0x238, +0x244, +0x268, +0x274, +0x280, +0x330),
                                    //       mapAIDToGAD reads +0x364 when FERider is 0
    cFERider* FERider;              // 0x064 [O] (0x74 in On Tour); [R] the ctor stores 0; [U] linkToFERider
                                    //       (cRiderAnim_linkToFERider) sets it, linkToRider clears it; mapAIDToGAD reads +0xCD8
                                    //       through it; onExpireBLENDTO_AIR tests it
    char unk_068[0x8];              // 0x068 tail padding to the 16-byte-aligned size 0x70 (never accessed)

    // [R] cFERider_compileModel inlines it: the base constructor (out of line), cRiderAnim_vtbl, Rider and FERider 0.
    cRiderAnim() { Rider = 0; FERider = 0; }

    // Turns every animation by angle about the vertical. (cRiderAnimBase's of this name, which retail has inline in the
    // rider's code.)
    void setHeadingOffset(float angle)
    {
        OrientationOffset.P = t4vect_Origin;
        OrientationOffset.Q = AxisAngle(t4vect_ZAxis, -angle);
    }

    // The cRiderAnimBase virtuals (cRiderAnim_vtbl slots 2-4; slot 1 is the implicit destructor, whose retail copy
    // cRiderAnim__cRiderAnim__FPv in ai/control/handplantcontrol is written as a C function).
    virtual void updateRule(cAnimSequencer* x, cAnimSequence* anim, float dt) __asm__("cRiderAnim_updateRule");
    virtual void expireRule(cAnimSequencer* ev, cAnimSequence* data) __asm__("cRiderAnim_expireRule");
    virtual int mapAIDToGAD(int aid) const __asm__("cRiderAnim_mapAIDToGAD");

    // Methods bound to their retail symbols by asm labels.
    void checkForSoundEvents(cAnimSequence* sequence) __asm__("cRiderAnim_checkForSoundEvents");
    bool updatePosNegSlider(void* x, cAnimSequence* anim, int posAnim, int negAnim, float dt, float weight)
        __asm__("cRiderAnim_updatePosNegSlider");
    bool update3Cycle(void* x, cAnimSequence* anim, int negAnim, int cenAnim, float dt, float w, int posAnim)
        __asm__("cRiderAnim_update3Cycle");
    bool update5Cycle(cAnimSequencer* x, cAnimSequence* anim, float dt, int negEndAnim, int negMidAnim, int cenAnim,
                      int posMidAnim, int posEndAnim, float weight)
        __asm__("cRiderAnim_update5Cycle");
    bool updateIntoCycle(cAnimSequencer* x, cAnimSequence* anim, float dt, int intoAnim, int cycleAnim)
        __asm__("cRiderAnim_updateIntoCycle");
    int onUpdateASYNC_CRUISE3(cAnimSequencer* sequencer, int *sequence, float deltaTime)
        __asm__("cRiderAnim_onUpdateASYNC_CRUISE3");
    int onUpdateASYNC_CRUISE5(cAnimSequencer* x, int* anim, float dt) __asm__("cRiderAnim_onUpdateASYNC_CRUISE5");
    bool onUpdateASYNC_RAIL(cAnimSequencer* sequencer, cAnimSequence* sequence, float deltaTime)
        __asm__("cRiderAnim_onUpdateASYNC_RAIL");
    bool onUpdateASYNC_BRAKE(cAnimSequencer* sequencer, cAnimSequence* sequence, float dt)
        __asm__("cRiderAnim_onUpdateASYNC_BRAKE");
    int onUpdateASYNC_UBERGRIND(cAnimSequencer* sequencer, int *sequence, float deltaTime)
        __asm__("cRiderAnim_onUpdateASYNC_UBERGRIND");
    bool onUpdateASYNC_PREWIND(cAnimSequencer* x, cAnimSequence* anim, float dt)
        __asm__("cRiderAnim_onUpdateASYNC_PREWIND");
    bool onUpdateASYNC_AIR_ADJ(cAnimSequencer* x, cAnimSequence* anim, float dt)
        __asm__("cRiderAnim_onUpdateASYNC_AIR_ADJ");
    bool onUpdateASYNC_GATEROCK(cAnimSequencer* x, cAnimSequence* anim, float dt)
        __asm__("cRiderAnim_onUpdateASYNC_GATEROCK");
    int onUpdateASYNC_HANDPLANT(cAnimSequencer* sequencer, int *sequence, float deltaTime)
        __asm__("cRiderAnim_onUpdateASYNC_HANDPLANT");
    int onUpdateASYNC_BP_BAL(cAnimSequencer* x, int* anim, float dt) __asm__("cRiderAnim_onUpdateASYNC_BP_BAL");
    bool onUpdateASYNC_BP_INTO(cAnimSequencer* x, cAnimSequence* anim, float dt)
        __asm__("cRiderAnim_onUpdateASYNC_BP_INTO");
    bool onUpdateASYNC_BP_PIVOT(cAnimSequencer* x, cAnimSequence* anim, float dt)
        __asm__("cRiderAnim_onUpdateASYNC_BP_PIVOT");
    bool onUpdateFWD(cAnimSequencer* x, cAnimSequence* anim, float dt) __asm__("cRiderAnim_onUpdateFWD");
    bool onUpdateHOLD_LAST(cAnimSequencer* x, cAnimSequence* anim, float dt) __asm__("cRiderAnim_onUpdateHOLD_LAST");
    bool onUpdateCYCLE(cAnimSequencer* x, cAnimSequence* anim, float dt) __asm__("cRiderAnim_onUpdateCYCLE");
    int onExpireINTO_SPIN_CYC(cAnimSequencer* sequencer, int* sequence) __asm__("cRiderAnim_onExpireINTO_SPIN_CYC");
    int onExpireBLENDTO_AIR(int sequencer, int sequence) __asm__("cRiderAnim_onExpireBLENDTO_AIR");
    int onExpireINTO_PRESS(int sequencer, int sequence) __asm__("cRiderAnim_onExpireINTO_PRESS");
    int onExpireINTO_AIR(cAnimSequencer* sequencer, cAnimSequence* sequence) __asm__("cRiderAnim_onExpireINTO_AIR");
    int onExpireINTO_CRUISE(cAnimSequencer* sequencer, cAnimSequence* sequence)
        __asm__("cRiderAnim_onExpireINTO_CRUISE");
    int onExpireBLENDTO_CRUISE(cAnimSequencer* sequencer, cAnimSequence* sequence)
        __asm__("cRiderAnim_onExpireBLENDTO_CRUISE");
    int onExpireBLENDTO_RAIL(cAnimSequencer* sequencer, cAnimSequence* sequence)
        __asm__("cRiderAnim_onExpireBLENDTO_RAIL");
    int onExpireINTO_FL_STAND(cAnimSequencer* sequencer, cAnimSequence* sequence)
        __asm__("cRiderAnim_onExpireINTO_FL_STAND");
    int onExpireINTO_RSFS(cAnimSequencer* sequencer, cAnimSequence* sequence) __asm__("cRiderAnim_onExpireINTO_RSFS");
    int onExpireBLENDTO_GEAR_CYC(cAnimSequencer* sequencer, cAnimSequence* sequence)
        __asm__("cRiderAnim_onExpireBLENDTO_GEAR_CYC");
    void triggerAnimSound(unsigned short soundId) __asm__("cRiderAnim_triggerAnimSound");
    void linkToRider(cRider* rider) __asm__("cRiderAnim_linkToRider");
    void linkToFERider(cFERider* feRider) __asm__("cRiderAnim_linkToFERider");
    void writeToReplayFrame(cReplayFramePtr* stream) __asm__("cRiderAnim_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* stream) __asm__("cRiderAnim_readFromReplayFrame");
};

CHECK_OFFSET(cRiderAnim, Rider, 0x060);
CHECK_OFFSET(cRiderAnim, FERider, 0x064);
CHECK_OFFSET(cRiderAnim, unk_068, 0x068);
CHECK_SIZE(cRiderAnim, 0x070);
RETAIL_VTABLE_ALIAS("_vt$10cRiderAnim", "cRiderAnim_vtbl")

extern void* cRiderAnim_vtbl[];

void cRiderAnim__cRiderAnim(void* vself, int flags) __asm__("cRiderAnim__cRiderAnim__FPv");

#endif /* AI_RIDERANIM_H */
