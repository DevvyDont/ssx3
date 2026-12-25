#include "common.h"
#include "ui/uithing.h"
#include "ui/uistatestack.h"
#include "ui/uistate.h"
#include "ui/uiscreen.h"
#include "util/list.h"
#include "ui/uianimation.h"

#ifdef SKIP_ASM
struct cList;
struct cListNode;
cListNode* cList_first(cList*) __asm__("cList_first__FP5cList");
#endif

//100%
INCLUDE_ASM("ui/uistatestack", _$_13cUIStateStack);
#ifdef SKIP_ASM
// ~cUIStateStack (g++'s symbol): kept a C function, since ~cList inlined for the member at +0x1C cannot match.

/**
 * Destroys a UI state stack: destroys its states (cUIStateStack::destroyStates), then its two lists.
 *
 * The lists are the main stack (+0x0) and the explicit stack (+0x1C); bit 0 of @p flags frees the object. The UI engine
 * destructor ~cUIEngine runs it on its mStateStack.
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
/**
 * Destroys a UI state stack: destroys its states (destroyStates); the explicit stack and the main stack lists are
 * then destroyed by their own destructors.
 */
cUIStateStack::~cUIStateStack()
{
    destroyStates();
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", enableState__13cUIStateStackc);
#ifdef SKIP_ASM
// One attribute bit or field of a state (cUIState::mAttrBits), set through a call as retail's code does.
static inline void setStateVisible(cUIState* state, int visible) { state->mAttrBits.mVisible = visible; }
static inline void setStateEnabled(cUIState* state, int enabled) { state->mAttrBits.mEnabled = enabled; }
static inline void setStateMode(cUIState* state, int mode) { state->mAttrBits.mMode = mode; }
static inline void setStateFirstTime(cUIState* state, int firstTime) { state->mAttrBits.mFirstTime = firstTime; }
static inline void setStatePendingDelete(cUIState* state, int pending) { state->mAttrBits.mPendingDelete = pending; }

/**
 * Enables the first non-explicit state of mode @p id on a state stack: sets it visible, enabled and first-time, mode
 * kPENDINGCREATE.
 *
 * Modes are bits 8..13 of the state's attribute word (+0x1C); explicit states (bit 6) are skipped.
 * cUIStateStack::updateLoop uses it to bring up a kPENDINGNEXT or kNOFOCUS state when nothing is current.
 *
 * @param id  the mode to look for
 * @return true when a state was enabled, else false
 */
bool cUIStateStack::enableState(char id)
{
    cUIState* state = (cUIState*)mStack.first();
    if (state != 0) {
        do {
            if ((((unsigned int)state->mAttrState >> 8) & 0x3F) == id && ((state->mAttrState >> 6) & 1) == 0) {
                setStateVisible(state, 1);
                setStateEnabled(state, 1);
                setStateMode(state, cUIState::kPENDINGCREATE);
                setStateFirstTime(state, 1);
                return true;
            }
            state = (cUIState*)state->mpNext;
        } while (!state->isSentinel());
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", checkForState__13cUIStateStackc);
#ifdef SKIP_ASM
/**
 * Returns whether a state stack holds a non-explicit state of mode @p id.
 *
 * cUIStateStack::updateLoop uses it with kPENDINGNEXT when a popup closes.
 *
 * @param id  the mode to look for
 * @return true when one exists, else false
 */
bool cUIStateStack::checkForState(char id)
{
    cUIState* state = (cUIState*)mStack.first();
    if (state != 0) {
        do {
            if ((((unsigned int)state->mAttrState >> 8) & 0x3F) == id && ((state->mAttrState >> 6) & 1) == 0) {
                return true;
            }
            state = (cUIState*)state->mpNext;
        } while (!state->isSentinel());
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", render2D__13cUIStateStack);
#ifdef SKIP_ASM
/**
 * Draws a state stack: calls virtual slot 15 (2D render) on every visible state of the main and explicit lists.
 *
 * Visible is bit 3 of a state's attribute word (+0x1C). cUIEngine::render2D calls it on the engine's state stack.
 */
void cUIStateStack::render2D()
{
    cUIState* n = (cUIState*)cList_first((cList*)this);
    if (((char*)n) != 0) {
        do {
            if ((n->mAttrState >> 3) & 1) {
                n->onRender2D();
            }
            n = (cUIState*)n->mpNext;
        } while (!n->isSentinel());
    }
    n = (cUIState*)mExplicitStack.first();
    if (((char*)n) != 0) {
        do {
            if ((n->mAttrState >> 3) & 1) {
                n->onRender2D();
            }
            n = (cUIState*)n->mpNext;
        } while (!n->isSentinel());
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", render3D__13cUIStateStack);
#ifdef SKIP_ASM
/**
 * Does nothing: the state stack's 3D render.
 *
 * cUIEngine::render3D calls it on the engine's state stack.
 */
void cUIStateStack::render3D()
{
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", updateLoop__13cUIStateStack);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Runs one pass of the UI state life cycle over the enabled states of a state stack's main list.
 *
 * By mode (cUIState::tUIStateMode, attribute bits 8..13): kPENDINGCREATE calls onCreateScreen and becomes
 * kGAINTRANSITION (a popup also shows its parent chain with cUIStateStack::setVisibleToChain and sends the parent
 * kONPOPUPCREATE through onPopupEvent); kGAINTRANSITION waits for onGainTransition (passed the first-time bit) to
 * return true, then kGAINFOCUS; kGAINFOCUS calls onGainFocus and becomes kUPDATE; kUPDATE calls onUpdate each pass;
 * kLOSETRANSITION waits for onLoseTransition, then kLOSEFOCUS; kLOSEFOCUS calls onLoseFocus and onDestroyScreen,
 * becomes kNOFOCUS and is disabled. A closing popup is
 * marked pending delete, lowers its parent's popup count (re-enabling the parent at 0) and sends it kONPOPUPDESTROY;
 * but when a kPENDINGNEXT state exists (checked unless the push-check bit 14 is set) it only hides its parent chain. A
 * pending-delete state is unlinked and deleted, others are hidden. When nothing is current afterwards,
 * a kPENDINGNEXT state (or else a kNOFOCUS one) is enabled with cUIStateStack::enableState. Changed states run
 * cUIState::updateScreens.
 *
 * @return nonzero when a state finished closing and none started in this pass (cUIStateStack::update then runs another pass)
 */
int cUIStateStack::updateLoop()
{
    int popped = 0;
    int any = 0;
    cUIState* n = (cUIState*)cList_first((cList*)this);
    if (n != 0) {
        while (!n->isSentinel()) {
            cUIState* next = (cUIState*)n->mpNext;
            if ((n->mAttrState >> 5) & 1) {
                switch ((signed char)n->mAttrBits.mMode) {
                case cUIState::kPENDINGCREATE:
                    any = 1;
                    n->onCreateScreen();
                    n->mAttrBits.mMode = cUIState::kGAINTRANSITION;
                    n->updateScreens();
                    if (n->mAttrState & 1) {
                        cUIState* parent = n->mpParentState;
                        if (parent != 0) {
                            setVisibleToChain(parent, true, true);
                            parent->onPopupEvent(n, cUIState::kONPOPUPCREATE);
                        }
                    }
                case cUIState::kGAINTRANSITION:
                    if (n->onGainTransition((n->mAttrState >> 4) & 1)) {
                        n->mAttrBits.mMode = cUIState::kGAINFOCUS;
                    }
                    n->mAttrBits.mFirstTime = 0;
                    n->updateScreens();
                    break;
                case cUIState::kGAINFOCUS:
                    if ((n->mAttrState >> 4) & 1) {
                        n->onGainTransition(true);
                        n->mAttrBits.mFirstTime = 0;
                    }
                    n->onGainFocus(0);
                    n->mAttrBits.mMode = cUIState::kUPDATE;
                    n->updateScreens();
                    break;
                case cUIState::kUPDATE:
                    n->onUpdate();
                    n->updateScreens();
                    break;
                case cUIState::kLOSETRANSITION:
                    if (n->onLoseTransition()) {
                        n->mAttrBits.mMode = cUIState::kLOSEFOCUS;
                    }
                    n->mAttrBits.mFirstTime = 1;
                    n->updateScreens();
                    break;
                case cUIState::kLOSEFOCUS: {
                    int top;
                    int found = 0;
                    popped = 1;
                    n->onLoseFocus(0);
                    n->onDestroyScreen();
                    n->mAttrBits.mMode = cUIState::kNOFOCUS;
                    n->mAttrBits.mEnabled = 0;
                    if ((n->mAttrState >> 7) & 1) {
                        n->removeFromList();
                    }
                    top = n->mAttrState & 1;
                    if (top) {
                        cUIState* parent = n->mpParentState;
                        popped = 0;
                        if (((n->mAttrState >> 14) & 1) == 0) {
                            found = checkForState(cUIState::kPENDINGNEXT);
                        } else {
                            found = 0;
                        }
                        if (found == 0) {
                            n->mAttrBits.mPendingDelete = 1;
                            if (parent != 0) {
                                if (parent->mAttrBits.mHasPopup != 0) {
                                    parent->mAttrBits.mHasPopup = parent->mAttrBits.mHasPopup - 1;
                                }
                                parent->mAttrBits.mEnabled = parent->mAttrBits.mHasPopup == 0;
                                parent->onPopupEvent(n, cUIState::kONPOPUPDESTROY);
                            }
                        } else if (parent != 0) {
                            setVisibleToChain(parent, false, true);
                        }
                    }
                    if (n != 0) {
                        if ((n->mAttrState >> 7) & 1) {
                            n->removeFromList();
                            delete n;
                        } else {
                            n->mAttrBits.mVisible = 0;
                        }
                    }
                    if (top == 0 || found != 0) {
                        if (getCurrentState() == 0 && !enableState(cUIState::kPENDINGNEXT)) {
                            enableState(cUIState::kNOFOCUS);
                        }
                    }
                    break;
                }
                }
            }
            n = next;
        }
    }
    if (popped) {
        return any ^ 1;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uistatestack", update__13cUIStateStack);
#ifdef SKIP_ASM
/**
 * Updates a state stack: runs cUIStateStack::updateLoop (a second pass when the first returns nonzero), then updates the explicit
 * states.
 *
 * Every state of the explicit list (+0x1C) gets virtual slot 12 when enabled and cUIState::updateScreens. The UI engine
 * update cUIEngine::update calls it.
 */
void cUIStateStack::update()
{
    if (updateLoop() != 0) {
        updateLoop();
    }
    cListNode* n = mExplicitStack.first();
    if (n != 0) {
        do {
            if ((((cUIState*)n)->mAttrState >> 5) & 1) {
                ((cUIState*)n)->onUpdate();
            }
            ((cUIState*)n)->updateScreens();
            n = n->mpNext;
        } while (!n->isSentinel());
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", pop__13cUIStateStacki);
#ifdef SKIP_ASM
/**
 * Closes the top @p count states of a state stack: sets each to mode 6 (kLOSETRANSITION) and pending delete.
 *
 * Popups and front-end states call it with 1 to close themselves; the states then leave through cUIStateStack::updateLoop.
 *
 * @param count  how many states to close
 * @return the state below the closed ones, or null
 */
cUIState* cUIStateStack::pop(int count)
{
    cUIState* state = (cUIState*)mStack.first();
    int i;
    for (i = 0; i < count; i++) {
        if (state == 0) {
            goto done;
        }
        setStateMode(state, cUIState::kLOSETRANSITION);
        setStatePendingDelete(state, 1);
        state = (cUIState*)state->mpNext;
    }
done:
    return state;
}
#endif


//100%
INCLUDE_ASM("ui/uistatestack", pop1__13cUIStateStackP8cUIState);
#ifdef SKIP_ASM
/**
 * Closes one active state: when @p node is enabled and in kUPDATE it becomes kLOSETRANSITION and pending delete.
 *
 * Nothing in the retail code references it.
 *
 * @param node  the state to close
 */
void cUIStateStack::pop1(cUIState* node)
{
    int flags = node->mAttrState;
    if (((flags >> 5) & 1) && (((unsigned int)flags >> 8) & 0x3F) == cUIState::kUPDATE) {
        node->mAttrState = (flags & ~0x3F00) | 0x680;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", pushExplicit__13cUIStateStackP8cUIState);
#ifdef SKIP_ASM
/**
 * Adds an explicit state: enables it, notifies it and appends it to the stack's second list.
 *
 * Sets mEnabled and mExplicit (0x60) in the state's mAttrState, calls its onCreateScreen (virtual slot 4, empty in
 * cUIState) and adds it to the end of mExplicitStack, not the main stack mStack.
 *
 * @param state  the state to add (On Tour pPushState)
 */
void cUIStateStack::pushExplicit(cUIState* state)
{
    state->mAttrState |= 0x60;
    state->onCreateScreen();
    mExplicitStack.addToEnd(state);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", pushPopup__13cUIStateStackP8cUIState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// A state gets covered by a newly pushed one: it is no longer on top and sits one level deeper.
static inline void coverState(cUIState* state)
{
    state->mAttrBits.mEnabled = 0;
    state->mAttrBits.mHasPopup = state->mAttrBits.mHasPopup + 1;
}

/**
 * Pushes a popup state onto the front of the state stack, covering the state beneath it.
 *
 * The covered state is the popup's parent when it has one, else the current front of the stack: it loses its
 * enabled bit and its popup level goes up by one. The popup gets its is-popup and enabled bits set.
 *
 * @param pPushState  the popup state to push
 */
void cUIStateStack::pushPopup(cUIState* pPushState)
{
    cUIState* top = pPushState->mpParentState;
    if (top != 0) {
        coverState(top);
    } else {
        top = (cUIState*)mStack.first();
        if (top != 0) {
            coverState(top);
        }
    }
    pPushState->mAttrBits.mIsPopup = 1;
    pPushState->mAttrBits.mEnabled = 1;
    mStack.addToFront(pPushState);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", pushSpecial__13cUIStateStackP8cUIStatebT2);
#ifdef SKIP_ASM
static inline int stateMode(cUIState* state) { return state->mAttrBits.mMode; }


/**
 * Pushes a state onto the front of the stack, choosing whether it starts enabled and whether the current one
 * dies.
 *
 * If the current (first enabled) state is in kUPDATE it moves to kLOSEFOCUS with mPendingDelete = @p
 * bDestroyCurrent; other modes are left alone. With no current state the new one is forced enabled and set to
 * kPENDINGCREATE. The pushed state's mEnabled becomes @p bEnable.
 *
 * @param pPushState       the state to push
 * @param bEnable          whether the pushed state starts enabled
 * @param bDestroyCurrent  stored as the current state's mPendingDelete when it is in kUPDATE
 */
void cUIStateStack::pushSpecial(cUIState* pPushState, bool bEnable, bool bDestroyCurrent)
{
    cUIState* cur = (cUIState*)getCurrentState();
    if (cur != 0) {
        if (((cur->mAttrState >> 5) & 1) && stateMode(cur) == cUIState::kUPDATE) {
            cur->mAttrBits.mMode = cUIState::kLOSEFOCUS;
            cur->mAttrBits.mPendingDelete = bDestroyCurrent;
        }
    } else {
        bEnable = true;
        pPushState->mAttrBits.mMode = cUIState::kPENDINGCREATE;
    }
    mStack.addToFront(pPushState);
    pPushState->mAttrBits.mEnabled = bEnable;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", push__13cUIStateStackP8cUIState);
#ifdef SKIP_ASM
/**
 * Pushes a state onto the front of the stack, retiring the state on top.
 *
 * When the top state is enabled, not explicit and in a mode below 6, it is set to mode 6 with mPendingDelete,
 * and the new state starts disabled in mode 1, probably until the old one has left; otherwise the new state
 * starts enabled in mode 2.
 *
 * @param pPushState  the state to push
 */
void cUIStateStack::push(cUIState* pPushState)
{
    int covered = 0;
    cUIState* top = (cUIState*)mStack.first();
    if (top != 0) {
        int attrBits = top->mAttrState;
        if (((attrBits >> 5) & 1) && ((attrBits >> 6) & 1) == 0 && stateMode(top) < 6) {
            covered = 1;
            top->mAttrBits.mMode = 6;
            top->mAttrBits.mPendingDelete = 1;
        }
    }
    if (covered) {
        pPushState->mAttrBits.mMode = 1;
        pPushState->mAttrBits.mEnabled = 0;
    } else {
        pPushState->mAttrBits.mMode = 2;
        pPushState->mAttrBits.mEnabled = 1;
    }
    mStack.addToFront(pPushState);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", pushCheck__13cUIStateStackP8cUIState);
#ifdef SKIP_ASM
static inline void setPendingDelete(cUIState* state, int v) { state->mAttrBits.mPendingDelete = v; }
static inline void setPushCheck(cUIState* state, int v) { state->mAttrBits.mPushCheck = v; }

// Release-build assert: expands to an empty do { } while (0); the leftover loop notes shape register
// allocation of the pinned-state loop the way the target has it.
#define ASSERT_F4C0(cond) do { } while (0)

/**
 * Pushes a state onto the UI state stack, deciding from the states below whether it covers them.
 *
 * Popup states at the top (bit 0 set) are walked first: each whose mode is below 6 becomes 7 (pending removal) with bit
 * 7 set, and bit 14 is set on each. If any were skipped, or the first normal state has bit 5 set, and that state is not
 * explicit (bit 6) and still active (mode below 6), it is marked mode 6 with bit 7 and the new state @p st gets mode 1
 * with bit 5 clear; otherwise @p st gets mode 2 with bit 5 set. @p st is then added at the list front.
 *
 * @param pPushState  the state to push
 */
void cUIStateStack::pushCheck(cUIState* pPushState)
{
    int covered = 0;
    int skipped = 0;
    cUIState* top = (cUIState*)mStack.first();
    if (top != 0) {
        while (top->mAttrBits.mIsPopup) {
            ASSERT_F4C0(top != 0);
            if (top->mAttrBits.mMode < 6) {
                top->mAttrBits.mMode = 7;
                ASSERT_F4C0(top->mAttrBits.mMode == 7);
                setPendingDelete(top, 1);
            }
            setPushCheck(top, 1);
            top = (cUIState*)top->mpNext;
            skipped = 1;
        }
        // the whole flag word, cUIState::mAttrState
        int stateFlags = top->mAttrState;
        if (skipped || ((stateFlags >> 5) & 1)) {
            if (((stateFlags >> 6) & 1) == 0 && stateMode(top) < 6) {
                covered = 1;
                top->mAttrBits.mMode = 6;
                top->mAttrBits.mPendingDelete = 1;
            }
        }
    }
    if (covered) {
        pPushState->mAttrBits.mMode = 1;
        pPushState->mAttrBits.mEnabled = 0;
    } else {
        pPushState->mAttrBits.mMode = 2;
        pPushState->mAttrBits.mEnabled = 1;
    }
    mStack.addToFront(pPushState);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", popToFloor__13cUIStateStack);
#ifdef SKIP_ASM
struct cList;
void* cList_first_2(cList*) __asm__("cList_first__FP5cList");

static inline void setMode(cUIState* state, int mode) { state->mAttrBits.mMode = mode; }

/**
 * Closes the popups on top of a state stack down to a pop floor; returns the state where it stopped.
 *
 * Walks from the top while the state is a popup (bit 0) without the pop-floor bit (15); each one below mode 6 is set to
 * mode 7 (closed) and pending delete. The challenge popup code calls it.
 *
 * @return the first non-popup or pop-floor state, or null
 */
cUIState* cUIStateStack::popToFloor()
{
    cUIState* n = (cUIState*)cList_first_2(((cList*)this));
    if (n != 0) {
        while (n->mAttrBits.mIsPopup) {
            // mPopFloor read as the whole word, cUIState::mAttrState
            if ((n->mAttrState >> 15) & 1) {
                break;
            }
            if (n->mAttrBits.mMode < 6) {
                setMode(n, 7);
                setPendingDelete(n, 1);
            }
            n = (cUIState*)n->mpNext;
        }
        return n;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_popToState);
#ifdef SKIP_ASM
struct cList;

struct cUIStateStack_popToState_node {
    char pad0[0x1C];   // cListNode (mpNext: cUIStateStack_popToState_next), cUIState up to mAttrState
    unsigned int mIsPopup : 1;
    unsigned int b1 : 5;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int id : 6;
};

/** The state below @p n on the stack: its cListNode::mpNext (on the host the vptr comes first, so not at 0x4). */
static inline cUIStateStack_popToState_node* cUIStateStack_popToState_next(cUIStateStack_popToState_node* n)
{
    return (cUIStateStack_popToState_node*)((cUIState*)n)->mpNext;
}

static inline void cUIStateStack_popToState_setId(cUIStateStack_popToState_node* n, int v) { n->id = v; }
static inline void cUIStateStack_popToState_setB7(cUIStateStack_popToState_node* n, int v) { n->mPendingDelete = v; }

/**
 * Closes all popups on top of a state stack; returns the first non-popup state.
 *
 * Each popup below mode 6 is set to mode 7 (closed) and pending delete. The trophy and file screens call it.
 *
 * @param list  the state stack (its main list)
 * @return the first non-popup state, or null
 */
extern "C" cUIStateStack_popToState_node* cUIStateStack_popToState(cUIStateStack* list)
{
    cUIStateStack_popToState_node* n = (cUIStateStack_popToState_node*)cList_first_2(((cList*)list));
    if (n != 0) {
        if (n->mIsPopup) {
            do {
                if (n->id < 6) {
                    cUIStateStack_popToState_setId(n, 7);
                    cUIStateStack_popToState_setB7(n, 1);
                }
                n = cUIStateStack_popToState_next(n);
            } while (n->mIsPopup);
        }
        return n;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_popToStateInclusive);
#ifdef SKIP_ASM
struct cList;

struct cUIStateStack_popToStateInclusive_node {
    char pad0[0x1C];   // cListNode (mpNext: cUIStateStack_popToStateInclusive_next), cUIState up to mAttrState
    unsigned int mIsPopup : 1;
    unsigned int b1 : 5;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int id : 6;
};

/** The state below @p n on the stack: its cListNode::mpNext (on the host the vptr comes first, so not at 0x4). */
static inline cUIStateStack_popToStateInclusive_node* cUIStateStack_popToStateInclusive_next(
    cUIStateStack_popToStateInclusive_node* n)
{
    return (cUIStateStack_popToStateInclusive_node*)((cUIState*)n)->mpNext;
}

static inline void cUIStateStack_popToStateInclusive_setId(cUIStateStack_popToStateInclusive_node* n, int v) { n->id = v; }
static inline void cUIStateStack_popToStateInclusive_setB7(cUIStateStack_popToStateInclusive_node* n, int v) { n->mPendingDelete = v; }

/**
 * Closes all popups on top of a state stack and the state under them; returns the state below that.
 *
 * Each closed state below mode 6 is set to mode 7 and pending delete. The pause and profile save screens call it.
 *
 * @param list  the state stack (its main list)
 * @return the next state down, or null
 */
extern "C" cUIStateStack_popToStateInclusive_node* cUIStateStack_popToStateInclusive(cUIStateStack* list)
{
    cUIStateStack_popToStateInclusive_node* n = (cUIStateStack_popToStateInclusive_node*)cList_first_2(((cList*)list));
    if (n != 0) {
        if (n->mIsPopup) {
            do {
                if (n->id < 6) {
                    cUIStateStack_popToStateInclusive_setId(n, 7);
                    cUIStateStack_popToStateInclusive_setB7(n, 1);
                }
                n = cUIStateStack_popToStateInclusive_next(n);
            } while (n->mIsPopup);
        }
        if (n->id < 6) {
            n->id = 7;
            n->mPendingDelete = 1;
        }
        return cUIStateStack_popToStateInclusive_next(n);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", setVisibleToChain__13cUIStateStackP8cUIStatebT2);
#ifdef SKIP_ASM
// Sets mVisible (bit 3 of mAttrState) unless the state's mMode (bits 8-13) is 6 or above. Retail reads and writes
// the whole word (lw/sw 0x1C), so the bits are handled on the int, not through tAttrState's halfword fields.
static inline void Set39F7B8(cUIState* s, int on)
{
    if ((((unsigned int)s->mAttrState >> 8) & 0x3F) < 6) {
        s->mAttrState = (s->mAttrState & ~8) | ((on & 1) << 3);
    }
}

/**
 * Sets the visible bit of a chain of states, from @p state down through the states that have a parent.
 *
 * Walks next links (mpNext) while the state's mpParentState is set, then also the last one when @p last is nonzero;
 * states in mode 6 or above are left alone. cUIStateStack::updateLoop uses it on a popup's parent chain.
 *
 * @param state  the first state of the chain
 * @param on  1 to show, 0 to hide
 * @param last  nonzero to include the state without a parent
 */
void cUIStateStack::setVisibleToChain(cUIState* state, bool on, bool last)
{
    if (state == 0) {
        return;
    }
    cUIState* cur = state;
    while (cur->mpParentState != 0) {
        Set39F7B8(cur, on);
        cur = (cUIState*)cur->mpNext;
    }
    state = cur;
    if (last != 0) {
        Set39F7B8(state, on);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", purgeNormalStates__13cUIStateStack);
#ifdef SKIP_ASM
struct cList;

static inline void setEnabled(cUIState* state, int v) { state->mAttrBits.mEnabled = v; }

/**
 * Marks every state on a UI state list for removal.
 *
 * Walks the list from cList_first to the sentinel and, in each state's mAttrState (+0x1C), sets mMode to 7 and
 * mPendingDelete and mEnabled to 1. Callers pass the UI engine's state stack (+0x18).
 *
 */
void cUIStateStack::purgeNormalStates()
{
    cUIState* n = (cUIState*)cList_first_2(((cList*)this));
    if (n != 0) {
        while (!n->isSentinel()) {
            cUIState* next = (cUIState*)n->mpNext;
            setMode(n, 7);
            setPendingDelete(n, 1);
            setEnabled(n, 1);
            n = next;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", destroyStates__13cUIStateStack);
#ifdef SKIP_ASM
struct cList;

static inline void cUIStateStack_destroyStates_purge(cList* list)
{
    cUIState* n = (cUIState*)list->first();
    if (((char*)n) != 0) {
        while (!n->isSentinel()) {
            char* next = (char*)n->mpNext;
            if (((n->mAttrState >> 6) & 1) == 0) {
                n->onDestroyScreen();
                delete n;
            }
            n = (cUIState*)next;
        }
    }
}

/**
 * Destroys the non-explicit states of a state stack's main and explicit lists.
 *
 * Each state without the explicit bit (6) gets virtual slot 5, then is deleted through slot 1 with 3. ~cUIStateStack
 * calls it first.
 */
void cUIStateStack::destroyStates()
{
    cUIStateStack_destroyStates_purge(((cList*)this));
    cUIStateStack_destroyStates_purge((cList*)&mExplicitStack);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", findState__13cUIStateStackUi);
#ifdef SKIP_ASM
/**
 * Finds a state by its hash name, searching the state stack and then the explicit-state list (+0x1C).
 *
 * @param id  the state's hash name (mHashName, On Tour hashName)
 * @return the first state with that hash name, or 0 when there is none
 */
cUIState* cUIStateStack::findState(unsigned int id)
{
    cUIState* n = (cUIState*)cList_first_2((cList*)this);
    if (n != 0) {
        while (!n->isSentinel()) {
            if (n->mHashName == id) {
                return n;
            }
            n = (cUIState*)n->mpNext;
        }
    }
    n = (cUIState*)mExplicitStack.first();
    if (n != 0) {
        while (!n->isSentinel()) {
            if (n->mHashName == id) {
                return n;
            }
            n = (cUIState*)n->mpNext;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", getCurrentState__13cUIStateStack);
#ifdef SKIP_ASM
struct cList;

/**
 * Returns the current state: the first state on the stack whose enabled bit (bit 5 of mAttrState) is set.
 *
 * @return that state, or 0 when no state on the stack is enabled
 */
void* cUIStateStack::getCurrentState()
{
    cUIState* n = (cUIState*)cList_first_2((cList*)this);
    if (((void*)n) != 0) {
        while (!n->isSentinel()) {
            if ((n->mAttrState >> 5) & 1) {
                return ((void*)n);
            }
            n = (cUIState*)((void*)n->mpNext);
        }
    }
    return 0;
}
#endif

struct cList;

//100%
INCLUDE_ASM("ui/uistatestack", getTopState__13cUIStateStack);
#ifdef SKIP_ASM
/**
 * Returns the top state of a state stack (the first node of its main list).
 *
 * lobbyman_postEventToTopScreen and a file-screen function use it on an engine's +0x18.
 *
 * @return the top state, or null
 */
void* cUIStateStack::getTopState()
{
    return cList_first_2((cList*)this);
}
#endif
