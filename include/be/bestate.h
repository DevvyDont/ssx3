#ifndef BE_BESTATE_H
#define BE_BESTATE_H
#pragma interface

// cBEPreRaceState / cBERaceState / cBEPostRaceState: the back end's three race states (before, during and after a race).
// cBE (cBE_getBE) keeps one singleton of each, created by the static getState (cBEPreRaceState_getState: the first call
// allocates 8 bytes "BEPreRace" / "BERace" / "BEPreRace" - the post-race state reuses the pre-race tag - with the cBEState
// ctor inlined: the argument goes to nextState, the vtable to 0x4) and freed by the virtual purgeState (operator delete,
// no destructor). Their virtuals hand out the BE interfaces by kind (getInterface) and run the state's enter/exit work.
// Instances: cBEPreRaceState_instance (pre-race), cBERaceState_instance (0x004A122C), cBEPostRaceState_instance (post-race) - On Tour's static
// `instance` members.
// EA's source: d:/ssx/code/source/be/bestate.cpp (preview assert path; its asserts name nextState and cBE's aBEState[]).
// Retail code: getState / getInterface / onExit / onEnter in units be/bestate (cBERaceState) and be/beprepoststate
// (cBEPreRaceState, cBEPostRaceState); the out-of-line ctors and purgeState in be/bedbreward.
//
// Size 0x8 (each): [R] the 8-byte allocations in getState; [O] On Tour's cBEState / cBEPreRaceState / cBERaceState /
// cBEPostRaceState are all 0x8 (nextState + vptr).
// Base: cBEState (On Tour: nextState, then the vptr; it declares the virtuals getInterface, purgeState, onExit, onEnter);
// the derived classes add no members. cBEState declares the first virtual, so its vptr follows its
// data (g++ 2.95): 0x4. Vtables (4 slots: 1 getInterface, 2 purgeState, 3 onExit, 4 onEnter): cBEPreRaceState_vtbl
// 0x0045AC18, cBERaceState_vtbl 0x0045ABE8, cBEPostRaceState_vtbl 0x0045ABB8.
//
// Real C++ classes (`#pragma interface`: no vtable or inline copy is emitted; the equates after each class bind g++'s
// vtable names to the retail tables). Evidence tags:
//   [R] the inlined ctor in getState (word 0 = the argument, word 1 = the vtable) and the out-of-line ctors
//       cBE*State_cBE*State (vtable at 0x4);
//   [P] the preview's assert "nextState < kBESTATE_NULL" (be/bestate.cpp);
//   [O] SSX On Tour's DWARF (class cBEState: nextState at 0x0, size 0x8).

#include "layout.h"
#include "vtable.h"

struct cBE;

// cBEState: the base of the three race states, for code that holds "some state" (cBE's aBEState[], [P] the
// preview's asserts). [O] On Tour class cBEState {int nextState; vptr} (0x8) declaring getInterface, purgeState,
// onExit, onEnter; [R] every derived state stores its vtable at 0x4 and fills the four slots below. cBEState's own
// vtable is never stored: its inline constructors' vptr store is overwritten by the derived one.
struct cBEState {
    int nextState;                  // 0x0 [O]; [P] assert "nextState < kBESTATE_NULL"; [R] getState stores its argument
                                    //     (cBE_getBE passes a state index)

    cBEState() {}
    cBEState(int next) : nextState(next) {}

    // The virtuals, in [O] On Tour's order (retail vtable slots 1-4).
    virtual void* getInterface(int kind) = 0;  // cBEInterface* getInterface(eBE_Interface)
    virtual void purgeState() = 0;             // operator delete of the singleton
    virtual void onExit() = 0;
    virtual void onEnter() = 0;

    // Methods bound to their retail symbols by asm labels.
    void gotoNextState() __asm__("cBEState_gotoNextState");

    static cBE* pBE __asm__("cBEState_pBE");
};

CHECK_OFFSET(cBEState, nextState, 0x0);
CHECK_SIZE(cBEState, 0x8);

struct cBEPreRaceState : cBEState {
    // inherited from cBEState: nextState (0x0), the vptr (0x4)

    cBEPreRaceState() __asm__("cBEPreRaceState_cBEPreRaceState");
    cBEPreRaceState(int next) : cBEState(next) {}

    // The cBEState virtuals it overrides (cBEPreRaceState_vtbl slots 1-4).
    virtual void* getInterface(int kind) __asm__("cBEPreRaceState_getInterface");
    virtual void purgeState() __asm__("cBEPreRaceState_purgeState");
    virtual void onExit() __asm__("cBEPreRaceState_onExit");
    virtual void onEnter() __asm__("cBEPreRaceState_onEnter");

    // Methods bound to their retail symbols by asm labels.
    static cBEState* getState(int nextState) __asm__("cBEPreRaceState_getState__FPv");

    static cBEPreRaceState* instance __asm__("cBEPreRaceState_instance");
};

CHECK_SIZE(cBEPreRaceState, 0x8);
RETAIL_VTABLE_ALIAS("_vt$15cBEPreRaceState", "cBEPreRaceState_vtbl")

struct cBERaceState : cBEState {
    // inherited from cBEState: nextState (0x0), the vptr (0x4)

    cBERaceState() __asm__("cBERaceState_cBERaceState");
    cBERaceState(int next) : cBEState(next) {}

    // The cBEState virtuals it overrides (cBERaceState_vtbl slots 1-4).
    virtual void* getInterface(int kind) __asm__("cBERaceState_getInterface");
    virtual void purgeState() __asm__("cBERaceState_purgeState");
    virtual void onExit() __asm__("cBERaceState_onExit");
    virtual void onEnter() __asm__("cBERaceState_onEnter");

    // Methods bound to their retail symbols by asm labels.
    static cBEState* getState(int nextState) __asm__("cBERaceState_getState__FPv");

    static cBERaceState* instance __asm__("cBERaceState_instance");
};

CHECK_SIZE(cBERaceState, 0x8);
RETAIL_VTABLE_ALIAS("_vt$12cBERaceState", "cBERaceState_vtbl")

struct cBEPostRaceState : cBEState {
    // inherited from cBEState: nextState (0x0), the vptr (0x4)

    cBEPostRaceState() __asm__("cBEPostRaceState_cBEPostRaceState");
    cBEPostRaceState(int next) : cBEState(next) {}

    // The cBEState virtuals it overrides (cBEPostRaceState_vtbl slots 1-4).
    virtual void* getInterface(int kind) __asm__("cBEPostRaceState_getInterface");
    virtual void purgeState() __asm__("cBEPostRaceState_purgeState");
    virtual void onExit() __asm__("cBEPostRaceState_onExit");
    virtual void onEnter() __asm__("cBEPostRaceState_onEnter");

    // Methods bound to their retail symbols by asm labels.
    static cBEState* getState(int nextState) __asm__("cBEPostRaceState_getState__FPv");

    static cBEPostRaceState* instance __asm__("cBEPostRaceState_instance");
};

CHECK_SIZE(cBEPostRaceState, 0x8);
RETAIL_VTABLE_ALIAS("_vt$16cBEPostRaceState", "cBEPostRaceState_vtbl")

#endif /* BE_BESTATE_H */
