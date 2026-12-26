#ifndef UI_UISTATESTACK_H
#define UI_UISTATESTACK_H

// cUIStateStack: the UI engine's stack of cUIState screens (cUIEngine::mStateStack, ui/uiengine.h): the normal stack
// and the explicit (popup / special) stack. Methods in ui/uistatestack: push, pushPopup, pushSpecial,
// pushExplicit, pop, popToState, findState, getTopState, render2D / render3D.
//
// Size 0x38 (On Tour's; it fills cUIEngine 0x18-0x4F, whose layout is verified). A FLAT layout, like main/game.h:
// member names, order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access through `this`
// in the methods falls on a member start (tools/gen/self_offsets.py).

#include "layout.h"
#include "util/list.h"

struct cUIStateStack_popToStateInclusive_node;
struct cUIStateStack_popToState_node;


struct cUIState;

struct cUIStateStack {
    cList mStack;                   // 0x000 [O]
    cList mExplicitStack;           // 0x01C [O]

    bool enableState(char id);
    bool checkForState(char id);
    void render2D();
    int updateLoop();
    void update();
    cUIState* pop(int count);
    void pop1(cUIState* node);
    void pushExplicit(cUIState* state);
    void push(cUIState* pPushState);
    void pushPopup(cUIState* pPushState);
    void pushSpecial(cUIState* pPushState, bool bEnable, bool bDestroyCurrent);
    void pushCheck(cUIState* pPushState);
    void setVisibleToChain(cUIState* state, bool on, bool last);
    void purgeNormalStates();
    void destroyStates();
    cUIState* findState(unsigned int id);
    cUIState* getCurrentState();
    void* getTopState();
    void render3D();

    // Destructor (g++ 2.95's symbol _$_13cUIStateStack): defined as the C function cUIStateStack__cUIStateStack in
    // ui/uistatestack.cpp, which inlines ~cList for both members (a real one cannot match the member at +0x1C).
    ~cUIStateStack();
    cUIState* popToFloor();
};

CHECK_OFFSET(cUIStateStack, mStack, 0x000);
CHECK_OFFSET(cUIStateStack, mExplicitStack, 0x01C);
CHECK_SIZE(cUIStateStack, 0x38);

extern "C" cUIStateStack_popToState_node* cUIStateStack_popToState(cUIStateStack* list);
extern "C" cUIStateStack_popToStateInclusive_node* cUIStateStack_popToStateInclusive(cUIStateStack* list);

#endif
