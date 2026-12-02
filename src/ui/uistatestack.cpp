#include "vtable.h"
#include "common.h"
#include "ui/uistate.h"
#include "ui/uianimation.h"
#include "ui/uistatestack.h"
#include "ui/uidata.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_pushExplicit);
#ifdef SKIP_ASM
struct cList;
struct cListNode;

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
INCLUDE_ASM("ui/uistatestack", cUIStateStack_pushPopup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cList;
void* cList_first(cList*) __asm__("cList_first__FP5cList");
struct cListNode;

struct cUIStateStack_pushPopup_sState {
    char pad0[0x1C];
    unsigned int mIsPopup : 1;
    unsigned int mHasPopup : 2;
    unsigned int mVisible : 1;
    unsigned int mFirstTime : 1;
    unsigned int mEnabled : 1;
    unsigned int rest : 26;
    cUIStateStack_pushPopup_sState* parent;   // 0x20
};

// A state gets covered by a newly pushed one: it is no longer on top and sits one level deeper.
static inline void cUIStateStack_pushPopup_cover(cUIStateStack_pushPopup_sState* st)
{
    st->mEnabled = 0;
    st->mHasPopup = st->mHasPopup + 1;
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
    cUIStateStack_pushPopup_sState* st = (cUIStateStack_pushPopup_sState*)pPushState;
    cUIStateStack_pushPopup_sState* top = st->parent;
    if (top != 0) {
        cUIStateStack_pushPopup_cover(top);
    } else {
        top = (cUIStateStack_pushPopup_sState*)mStack.first();
        if (top != 0) {
            cUIStateStack_pushPopup_cover(top);
        }
    }
    st->mIsPopup = 1;
    st->mEnabled = 1;
    mStack.addToFront((cListNode*)st);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_pushSpecial);
#ifdef SKIP_ASM
struct cListNode;

// The state's tAttrState word (+0x1C) as int bit-fields, under tAttrState's [O] names.
struct cUIStateStack_sState {
    char pad0[0x1C];
    unsigned int mIsPopup : 1;
    unsigned int mHasPopup : 2;
    unsigned int mVisible : 1;
    unsigned int mFirstTime : 1;
    unsigned int mEnabled : 1;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int mMode : 6;
};

static inline int cUIStateStack_stateId(cUIStateStack_sState* s) { return s->mMode; }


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
void cUIStateStack::pushSpecial(cUIState* pPushState, int bEnable, int bDestroyCurrent)
{
    cUIStateStack_sState* st = (cUIStateStack_sState*)pPushState;
    cUIStateStack_sState* cur = (cUIStateStack_sState*)getCurrentState();
    if (cur != 0) {
        if (((*(int*)((char*)cur + 0x1C) >> 5) & 1) && cUIStateStack_stateId(cur) == cUIState::kUPDATE) {
            cur->mMode = cUIState::kLOSEFOCUS;
            cur->mPendingDelete = bDestroyCurrent;
        }
    } else {
        bEnable = 1;
        st->mMode = cUIState::kPENDINGCREATE;
    }
    mStack.addToFront((cListNode*)st);
    st->mEnabled = bEnable;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_push);
#ifdef SKIP_ASM
struct cList;
void* cList_first(cList*) __asm__("cList_first__FP5cList");
struct cListNode;

// The state's tAttrState word (+0x1C) as int bit-fields, under tAttrState's [O] names.
struct cUIStateStack_push_sState {
    char pad0[0x1C];
    unsigned int mIsPopup : 1;
    unsigned int mHasPopup : 2;
    unsigned int mVisible : 1;
    unsigned int mFirstTime : 1;
    unsigned int mEnabled : 1;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int mMode : 6;
};

static inline int cUIStateStack_push_stateId(cUIStateStack_push_sState* s) { return s->mMode; }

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
    cUIStateStack_push_sState* st = (cUIStateStack_push_sState*)pPushState;
    int covered = 0;
    cUIStateStack_push_sState* top = (cUIStateStack_push_sState*)mStack.first();
    if (top != 0) {
        int attrBits = *(int*)((char*)top + 0x1C);
        if (((attrBits >> 5) & 1) && ((attrBits >> 6) & 1) == 0 && cUIStateStack_push_stateId(top) < 6) {
            covered = 1;
            top->mMode = 6;
            top->mPendingDelete = 1;
        }
    }
    if (covered) {
        st->mMode = 1;
        st->mEnabled = 0;
    } else {
        st->mMode = 2;
        st->mEnabled = 1;
    }
    mStack.addToFront((cListNode*)st);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_pushCheck);
#ifdef SKIP_ASM
struct cList;
void* cList_first(cList*) __asm__("cList_first__FP5cList");
struct cListNode;

struct cUIStateStack_pushCheck_sState {
    char pad0[0x4];
    cUIStateStack_pushCheck_sState* next;     // 0x4
    char pad8[0x1C - 0x8];
    unsigned int mIsPopup : 1;
    unsigned int b1 : 1;
    unsigned int b2 : 1;
    unsigned int mVisible : 1;
    unsigned int mFirstTime : 1;
    unsigned int mEnabled : 1;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int id : 6;
    unsigned int mPushCheck : 1;
};

static inline void setB7_F4C0(cUIStateStack_pushCheck_sState* s, int v) { s->mPendingDelete = v; }
static inline void setB14_F4C0(cUIStateStack_pushCheck_sState* s, int v) { s->mPushCheck = v; }
static inline int cUIStateStack_pushCheck_stateId(cUIStateStack_pushCheck_sState* s) { return s->id; }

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
    cUIStateStack_pushCheck_sState* st = (cUIStateStack_pushCheck_sState*)pPushState;
    int covered = 0;
    int skipped = 0;
    cUIStateStack_pushCheck_sState* top = (cUIStateStack_pushCheck_sState*)mStack.first();
    if (top != 0) {
        while (top->mIsPopup) {
            ASSERT_F4C0(top != 0);
            if (top->id < 6) {
                top->id = 7;
                ASSERT_F4C0(top->id == 7);
                setB7_F4C0(top, 1);
            }
            setB14_F4C0(top, 1);
            top = top->next;
            skipped = 1;
        }
        // the whole flag word: the node is a cUIState (same layout), its bits cUIState::mAttrState
        int stateFlags = ((cUIState*)top)->mAttrState;
        if (skipped || ((stateFlags >> 5) & 1)) {
            if (((stateFlags >> 6) & 1) == 0 && cUIStateStack_pushCheck_stateId(top) < 6) {
                covered = 1;
                top->id = 6;
                top->mPendingDelete = 1;
            }
        }
    }
    if (covered) {
        st->id = 1;
        st->mEnabled = 0;
    } else {
        st->id = 2;
        st->mEnabled = 1;
    }
    mStack.addToFront((cListNode*)st);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_popToFloor);
#ifdef SKIP_ASM
struct cList;
void* cList_first(cList*) __asm__("cList_first__FP5cList");

struct cUIStateStack_popToFloor_node {
    char pad0[0x4];
    cUIStateStack_popToFloor_node* next; // 0x4
    char pad8[0x1C - 0x8];
    unsigned int mIsPopup : 1;
    unsigned int b1 : 5;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int id : 6;
    unsigned int mPushCheck : 1;
    unsigned int mPopFloor : 1;
};

static inline void cUIStateStack_popToFloor_setId(cUIStateStack_popToFloor_node* n, int v) { n->id = v; }
static inline void cUIStateStack_popToFloor_setB7(cUIStateStack_popToFloor_node* n, int v) { n->mPendingDelete = v; }

/**
 * Closes the popups on top of a state stack down to a pop floor; returns the state where it stopped.
 *
 * Walks from the top while the state is a popup (bit 0) without the pop-floor bit (15); each one below mode 6 is set to
 * mode 7 (closed) and pending delete. The challenge popup code calls it.
 *
 * @param list  the state stack (its main list)
 * @return the first non-popup or pop-floor state, or null
 */
extern "C" cUIStateStack_popToFloor_node* cUIStateStack_popToFloor(cUIStateStack* list)
{
    cUIStateStack_popToFloor_node* n = (cUIStateStack_popToFloor_node*)cList_first(((cList*)list));
    if (n != 0) {
        while (n->mIsPopup) {
            // mPopFloor read as the whole word: the node is a cUIState (same layout), its bits cUIState::mAttrState
            if ((((cUIState*)n)->mAttrState >> 15) & 1) {
                break;
            }
            if (n->id < 6) {
                cUIStateStack_popToFloor_setId(n, 7);
                cUIStateStack_popToFloor_setB7(n, 1);
            }
            n = n->next;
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
void* cList_first(cList*) __asm__("cList_first__FP5cList");

struct cUIStateStack_popToState_node {
    char pad0[0x4];
    cUIStateStack_popToState_node* next; // 0x4
    char pad8[0x1C - 0x8];
    unsigned int mIsPopup : 1;
    unsigned int b1 : 5;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int id : 6;
};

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
    cUIStateStack_popToState_node* n = (cUIStateStack_popToState_node*)cList_first(((cList*)list));
    if (n != 0) {
        if (n->mIsPopup) {
            do {
                if (n->id < 6) {
                    cUIStateStack_popToState_setId(n, 7);
                    cUIStateStack_popToState_setB7(n, 1);
                }
                n = n->next;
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
void* cList_first(cList*) __asm__("cList_first__FP5cList");

struct cUIStateStack_popToStateInclusive_node {
    char pad0[0x4];
    cUIStateStack_popToStateInclusive_node* next; // 0x4
    char pad8[0x1C - 0x8];
    unsigned int mIsPopup : 1;
    unsigned int b1 : 5;
    unsigned int mExplicit : 1;
    unsigned int mPendingDelete : 1;
    unsigned int id : 6;
};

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
    cUIStateStack_popToStateInclusive_node* n = (cUIStateStack_popToStateInclusive_node*)cList_first(((cList*)list));
    if (n != 0) {
        if (n->mIsPopup) {
            do {
                if (n->id < 6) {
                    cUIStateStack_popToStateInclusive_setId(n, 7);
                    cUIStateStack_popToStateInclusive_setB7(n, 1);
                }
                n = n->next;
            } while (n->mIsPopup);
        }
        if (n->id < 6) {
            n->id = 7;
            n->mPendingDelete = 1;
        }
        return n->next;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_setVisibleToChain);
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
 * states in mode 6 or above are left alone. cUIStateStack_updateLoop uses it on a popup's parent chain.
 *
 * @param state  the first state of the chain
 * @param on  1 to show, 0 to hide
 * @param last  nonzero to include the state without a parent
 */
void cUIStateStack::setVisibleToChain(cUIState* state, int on, int last)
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
INCLUDE_ASM("ui/uistatestack", cUIStateStack_purgeNormalStates);
#ifdef SKIP_ASM
struct cList;
struct cListNode;
void* cList_first(cList*) __asm__("cList_first__FP5cList");
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");

struct cUIStateStack_purgeNormalStates_node {
    char pad0[0x4];
    cUIStateStack_purgeNormalStates_node* next; // 0x4
    char pad8[0x1C - 0x8];
    unsigned int b0 : 1;
    unsigned int b1 : 4;
    unsigned int b5 : 1;
    unsigned int b6 : 1;
    unsigned int b7 : 1;
    unsigned int id : 6;
};

static inline void cUIStateStack_purgeNormalStates_setId(cUIStateStack_purgeNormalStates_node* n, int v) { n->id = v; }
static inline void cUIStateStack_purgeNormalStates_setB7(cUIStateStack_purgeNormalStates_node* n, int v) { n->b7 = v; }
static inline void cUIStateStack_purgeNormalStates_setB5(cUIStateStack_purgeNormalStates_node* n, int v) { n->b5 = v; }

/**
 * Marks every state on a UI state list for removal.
 *
 * Walks the list from cList_first to the sentinel and, in each state's mAttrState (+0x1C), sets mMode to 7 and
 * mPendingDelete and mEnabled to 1. Callers pass the UI engine's state stack (+0x18).
 *
 */
void cUIStateStack::purgeNormalStates()
{
    cUIStateStack_purgeNormalStates_node* n = (cUIStateStack_purgeNormalStates_node*)cList_first(((cList*)this));
    if (n != 0) {
        while (!cListNode_isSentinel((cListNode*)n)) {
            cUIStateStack_purgeNormalStates_node* next = n->next;
            cUIStateStack_purgeNormalStates_setId(n, 7);
            cUIStateStack_purgeNormalStates_setB7(n, 1);
            cUIStateStack_purgeNormalStates_setB5(n, 1);
            n = next;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_destroyStates);
#ifdef SKIP_ASM
struct cList;
struct cListNode;
void* cList_first(cList*) __asm__("cList_first__FP5cList");
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");

static inline void cUIStateStack_destroyStates_purge(cList* list)
{
    cUIState* n = (cUIState*)list->first();
    if (((char*)n) != 0) {
        while (!cListNode_isSentinel((cListNode*)n)) {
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
INCLUDE_ASM("ui/uistatestack", cUIStateStack_findState);
#ifdef SKIP_ASM
struct cListNode;
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");

/**
 * Finds a state by its hash name, searching the state stack and then the explicit-state list (+0x1C).
 *
 * @param id  the state's hash name (mHashName, On Tour hashName)
 * @return the first state with that hash name, or 0 when there is none
 */
void* cUIStateStack::findState(int id)
{
    cUIState* n = (cUIState*)cList_first((cList*)this);
    if (((char*)n) != 0) {
        while (!cListNode_isSentinel((cListNode*)n)) {
            if (n->mHashName == id) {
                return ((char*)n);
            }
            n = (cUIState*)n->mpNext;
        }
    }
    n = (cUIState*)mExplicitStack.first();
    if (((char*)n) != 0) {
        while (!cListNode_isSentinel((cListNode*)n)) {
            if (n->mHashName == id) {
                return ((char*)n);
            }
            n = (cUIState*)n->mpNext;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_getCurrentState);
#ifdef SKIP_ASM
struct cList;
void* cList_first(cList*) __asm__("cList_first__FP5cList");
struct cListNode;
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");

/**
 * Returns the current state: the first state on the stack whose enabled bit (bit 5 of mAttrState) is set.
 *
 * @return that state, or 0 when no state on the stack is enabled
 */
void* cUIStateStack::getCurrentState()
{
    cUIState* n = (cUIState*)cList_first((cList*)this);
    if (((void*)n) != 0) {
        while (!cListNode_isSentinel((cListNode*)n)) {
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
void* cList_first(cList*) __asm__("cList_first__FP5cList");

//100%
INCLUDE_ASM("ui/uistatestack", cUIStateStack_getTopState);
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
    return cList_first((cList*)this);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", func_0039FB08);
#ifdef SKIP_ASM
/**
 * Copies the first 8 bytes of each of four 16-byte blocks (offsets 0x0, 0x10, 0x20, 0x30) from @p src to @p dst.
 *
 * Nothing in the retail code references it.
 *
 * @param dst  the destination
 * @param src  the source
 */
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern "C" void func_0039FB08(void *dst, void *src) {
    (*(long long *)((char*)(dst) + (0))) = (long long) (*(long long *)((char*)(src) + (0)));
    (*(long long *)((char*)(dst) + (0x10))) = (long long) (*(long long *)((char*)(src) + (0x10)));
    (*(long long *)((char*)(dst) + (0x20))) = (long long) (*(long long *)((char*)(src) + (0x20)));
    (*(long long *)((char*)(dst) + (0x30))) = (long long) (*(long long *)((char*)(src) + (0x30)));
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_cUIThing);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
struct cUIThing_cUIThing_sVec3 {
    float x;
    float y;
    float z;
};

extern cUIThing_cUIThing_sVec3 t3vect_Zero;
extern char cUIThing_vtbl[];


/**
 * Constructs the base UI widget object.
 *
 * Installs cUIThing_vtbl, sets the enabled/visible flags (bits 0, 1, 3, 6) and clears the rest, sets the alignment to
 * 9, makes the list node point at itself, clears +0xC, +0x10, +0x18, +0x38 and +0x3C, sets the colour to (1, 1, 1, 1),
 * the position, rotation and offset to zero and the scale to 1, and stores 4 and 6 at +0x6C and +0x70.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 * @return this
 */
extern "C" cUIThing* cUIThing_cUIThing(cUIThing* self, cUIScreen* pScreen, cUIThing* pParent)
{
    VPTR_OF(cListNode, self) = (void**)cUIThing_vtbl;
    self->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    self->mAttr.mWrap = false;
    self->mAttr.mLayer = 0;
    self->mAttr.mStatic = false;
    self->mAttr.mFocused = false;
    self->mAttr.mCached = false;
    self->mAttr.mActive = true;
    self->mAttr.mEnabled = true;
    self->mAttr.mVisible = true;
    self->mAttr.mPivot = kPivotTopLeft;
    self->mpNext = (cListNode*)(self);
    self->mpPrev = (cListNode*)(self);
    self->mpAnim = 0;
    self->mAnimPlaybackStatus = 0;
    self->mMiscData = 0;
    self->mColour.A = 1.0f;
    self->mColour.R = 1.0f;
    self->mColour.G = 1.0f;
    self->mColour.B = 1.0f;
    (*(cUIThing_cUIThing_sVec3*)&self->mAngle) = t3vect_Zero;
    self->mpParent = pParent;
    self->mHashName = 0;
    self->mpEvents = 0;
    (*(cUIThing_cUIThing_sVec3*)&self->mPosition) = t3vect_Zero;
    self->mScale.x = 1.0f;
    self->mScale.y = 1.0f;
    self->mScale.z = 1.0f;
    self->mpScreen = pScreen;
    (*(cUIThing_cUIThing_sVec3*)&self->mSize) = t3vect_Zero;
    self->mSound[0] = 4;
    self->mSound[1] = 6;
    return (self);
}
#else
extern t3Vector t3vect_Zero;

/**
 * Constructs the base UI widget object: the enabled / visible / active attribute bits set and the rest clear, the
 * pivot top-left, the list node linked to itself, no animation, misc data or events, the colour (1, 1, 1, 1), the
 * position, rotation and size zero and the scale 1, and the default sounds 4 and 6.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIThing::cUIThing(cUIScreen* pScreen, cUIThing* pParent)
{
    mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    mAttr.mWrap = false;
    mAttr.mLayer = 0;
    mAttr.mStatic = false;
    mAttr.mFocused = false;
    mAttr.mCached = false;
    mAttr.mActive = true;
    mAttr.mEnabled = true;
    mAttr.mVisible = true;
    mAttr.mPivot = kPivotTopLeft;
    mpNext = this;
    mpPrev = this;
    mpAnim = 0;
    mAnimPlaybackStatus = 0;
    mMiscData = 0;
    mColour.A = 1.0f;
    mColour.R = 1.0f;
    mColour.G = 1.0f;
    mColour.B = 1.0f;
    mAngle = t3vect_Zero;
    mpParent = pParent;
    mHashName = 0;
    mpEvents = 0;
    mPosition = t3vect_Zero;
    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mScale.z = 1.0f;
    mpScreen = pScreen;
    mSize = t3vect_Zero;
    mSound[0] = 4;
    mSound[1] = 6;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uistatestack", _$_8cUIThing);
#ifdef SKIP_ASM
/**
 * Destroys a UI thing: deletes its animation (mpAnim, when there is one); the cListNode base then unlinks it.
 */
cUIThing::~cUIThing()
{
    delete mpAnim;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_playAnimation);
#ifdef SKIP_ASM
extern "C" void cUIThing_deleteAnimation(cUIThing* self);
extern "C" void cUIAnimation_start(void* self, int mode, unsigned short v);

/**
 * Starts an animation on the UI thing, deleting the previous animation when it is a different one.
 *
 * Stores the playback mode in mAnimPlaybackStatus and the animation in mpAnim, then calls cUIAnimation_start().
 * On Tour's version also takes an expire flag, which this one does not.
 *
 * @param anim  the animation to play (On Tour cUIAnimation* pAnim)
 * @param mode  playback mode (On Tour playback)
 * @param frameNum     frame to start from (On Tour FrameNum)
 */
void cUIThing::playAnimation(void* anim, unsigned char mode, unsigned short frameNum)
{
    if ((void*)mpAnim != anim) {
        deleteAnimation();
    }
    mAnimPlaybackStatus = mode;
    mpAnim = (cUIAnimation*)anim;
    cUIAnimation_start(anim, mAnimPlaybackStatus, frameNum);
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_deleteAnimation);
#ifdef SKIP_ASM

/**
 * Deletes the UI thing's animation (mpAnim) and clears mpAnim.
 *
 * Does nothing when there is no animation.
 */
void cUIThing::deleteAnimation()
{
    if (mpAnim != 0) {
        delete mpAnim;
        mpAnim = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_setFrameByPercent);
#ifdef SKIP_ASM
extern "C" int cUIAnimation_getNumFrames(void* obj);

/**
 * Sets a UI thing's animation frame (+0xA of mpAnim) to its frame count times @p fraction, truncated.
 *
 * Does nothing without an animation. The count comes from cUIAnimation_getNumFrames.
 *
 * @param fraction  the position in the animation, 0..1
 */
void cUIThing::setFrameByPercent(float fraction)
{
    void* obj = mpAnim;
    if (obj != 0) {
        float frame = (float)cUIAnimation_getNumFrames(obj) * fraction;
        mpAnim->mFrameNum = (short)frame;
    }
}
#endif
//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_isLastAnimFrame);
#ifdef SKIP_ASM
extern "C" bool cUIAnimation_isLastFrame(int);

/**
 * Returns whether a UI thing's animation (mpAnim) is on its last frame; false without an animation.
 *
 * Uses cUIAnimation_isLastFrame.
 *
 * @return 1 at the last frame, else 0
 */
int cUIThing::isLastAnimFrame()
{
    int temp_4;
    int var_2;

    temp_4 = ((int)mpAnim);
    var_2 = 0;
    if (temp_4 != 0) {
        var_2 = cUIAnimation_isLastFrame(temp_4);
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_setUIData);
#ifdef SKIP_ASM
/**
 * Initialises a UI object from its screen-data record: hash name, layer, flags, visibility and event table.
 *
 * Copies the record's mHashID to mHashName and the low 5 bits of its mBaseFlags to the draw layer; the orientation
 * and wrap bits come from bits 6 and 7 of mBaseFlags and the visibility from bit 9, through the virtual setVisible.
 * mpEvents points at the record's mEventAnims.
 *
 * @param pObj  the object's record in the screen data (On Tour pObj)
 */
void cUIThing::setUIData(tUIBaseObject* pObj)
{
    mHashName = pObj->mHashID;
    mAttr.mLayer = pObj->mBaseFlagBits.mLayer;
    mAttr.mOrientation = ((int)pObj->mBaseFlags >> 6) & 1;
    setVisible(((int)pObj->mBaseFlags >> 9) & 1);
    mAttr.mWrap = pObj->mBaseFlagBits.mWrap;
    mpEvents = pObj->mEventAnims;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_applyPivot);
#ifdef SKIP_ASM
struct sUIAlignFlags14 {
    unsigned int lo : 13;
    unsigned int align : 6;
};

static inline unsigned int getUIAlign(void* self)
{
    return ((sUIAlignFlags14*)((char*)self + 0x14))->align;
}

/**
 * Moves a widget's draw position so that its alignment pivot lands on the given position.
 *
 * Unless alignment bit 0 (top) is set, y moves up by the full height (bit 2, bottom) or half of it (centre). Unless bit
 * 3 (left) is set, x moves left by the full width (bit 5, right) or half of it.
 *
 * @param pos   the position to adjust in place (On Tour pNewPosition)
 * @param size  the widget's size
 */
void cUIThing::applyPivot(t3Vector* pos, const t3Vector* size)
{
    unsigned int align = getUIAlign(this);
    if ((align & 1) == 0) {
        if (align & 4) {
            float height = size->y;
            pos->y -= height;
        } else {
            pos->y -= size->y * 0.5f;
        }
    }
    if ((align & 8) == 0) {
        if (align & 0x20) {
            pos->x -= size->x;
        } else {
            pos->x -= size->x * 0.5f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_getEngine__FPv);
#ifdef SKIP_ASM
/**
 * Returns the UI engine a widget belongs to.
 *
 * Follows the widget's mpScreen to the screen's mpState and returns that state's mpEngine.
 *
 * @return the UI engine
 */
cUIEngine* cUIThing::getEngine()
{
    return mpScreen->mpState->mpEngine;
}
#endif

//100%
INCLUDE_ASM("ui/uistatestack", cUIThing_getObjectByHashName);
#ifdef SKIP_ASM
/**
 * Returns this UI thing when its hash name matches; the base version does not search any children.
 *
 * @param hashname  the hash name to look for
 * @return this object when its mHashName equals @p hashname, otherwise 0
 */
cUIThing* cUIThing::getObjectByHashName(unsigned int hashname)
{
    return mHashName == hashname ? this : 0;
}
#endif

