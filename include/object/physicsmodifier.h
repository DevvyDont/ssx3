#ifndef OBJECT_PHYSICSMODIFIER_H
#define OBJECT_PHYSICSMODIFIER_H
#pragma interface

// cPhysicsModifier: the base of the physics modifiers a cMoveNode can own (tModifierBlock::Physics; in SSX 3 only
// cBoostModifier). Size 0x8: On Tour 0x8; the vptr follows the class's only data member (g++ 2.95 puts it after the data of
// the class that first declares virtuals): retail ctor cPhysicsModifier_cPhysicsModifier1 stores Active at 0x0 and cPhysicsModifier_vtbl at 0x4.
// Methods: ctor cPhysicsModifier_cPhysicsModifier1 (railmodifier unit), replay ctor cPhysicsModifier_cPhysicsModifier and writeToReplayFrame cPhysicsModifier_writeToReplayFrame
// (src/object/physicsmodifier.cpp), destructor cPhysicsModifier__cPhysicsModifier, update, signal, isActive,
// getPhysicsType (one-line defaults in src/object/all_in_one_object.cpp); vtable 0x004913B8 (6 slots). EA's source
// unknown.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"

struct cBxReplayFrame;

struct cPhysicsModifier {
    // What getPhysicsType (slot 5) reports (names ours): [R] cPhysicsModifier_getPhysicsType returns 0 and
    // cBoostModifier_getPhysicsType 1; [U] tModifierBlock_readFromReplayFrame rebuilds a cBoostModifier for
    // kPhysics_Boost.
    enum ePhysicsType { kPhysics_None = 0, kPhysics_Boost = 1 };
    int Active;                     // 0x00 [O] bool (4 bytes); [R] ctor cPhysicsModifier_cPhysicsModifier1 stores 1, the replay ctor
                                    //      cPhysicsModifier_cPhysicsModifier reads 4 bytes here; [U] isActive (lw 0x0)
    // 0x04: the vptr. [R] cPhysicsModifier_vtbl (0x004913B8); cBoostModifier ctors store cBoostModifier_vtbl
    //   (0x00490898). Slots:
    // inline: cBoostModifier's destructor inlines it (retail's out-of-line copy cPhysicsModifier__cPhysicsModifier
    // stays a C function)
    virtual ~cPhysicsModifier() {}                              // 1  ([R] cPhysicsModifier_vtbl; types [O])
    virtual void update() __asm__("cPhysicsModifier_update__FPv");                                      // 2
    virtual void signal(int signal, float arg) __asm__("cPhysicsModifier_signal__FPv");                 // 3
    virtual int isActive() __asm__("cPhysicsModifier_isActive__FPv");                     // 4
    virtual int getPhysicsType() __asm__("cPhysicsModifier_getPhysicsType__FPv");                               // 5
    virtual void writeToReplayFrame(cBxReplayFrame* data) __asm__("cPhysicsModifier_writeToReplayFrame");      // 6

    // Inline: retail's derived ctors (cBoostModifier's) inline it; its out-of-line copy is cPhysicsModifier1 below.
    cPhysicsModifier() { Active = 1; }
    cPhysicsModifier(cBxReplayFrame* obj) __asm__("cPhysicsModifier_cPhysicsModifier");

    // Methods bound to their retail symbols by asm labels.
    void * cPhysicsModifier1() __asm__("cPhysicsModifier_cPhysicsModifier1");
};

CHECK_OFFSET(cPhysicsModifier, Active, 0x00);
CHECK_SIZE(cPhysicsModifier, 0x8);
RETAIL_VTABLE_ALIAS("_vt$16cPhysicsModifier", "cPhysicsModifier_vtbl")

extern void* cPhysicsModifier_vtbl[];

#endif /* OBJECT_PHYSICSMODIFIER_H */
