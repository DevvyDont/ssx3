#include "vtable.h"
#include "common.h"
#include "ui/uiicon.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uipair.h"
#include "ui/uiprogress.h"
#include "ui/uitext.h"
#include "ui/uivector.h"
#include "ui/uithing.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uislider.h"
#include "ui/uiscrollbar.h"
#include "ui/uistate.h"
#include "ui/uiscreen.h"
#include "placementnew.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festaterewards.h"
#include "util/list.h"

#ifdef SKIP_ASM
extern "C" void cListNode_destroyListNode(void*);
struct cList;
struct cListNode;
extern "C" void* cList_cList(void* self);
#endif

//100%
INCLUDE_ASM("ui/uistate", cUISoundInterface_cUISoundInterface__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a UI sound interface: installs the base sound-interface vtable cUISoundInterface_vtbl.
 *
 * cFESound_cFESound runs it as its base constructor, and the static gUISoundNull is built with it.
 */
cUISoundInterface::cUISoundInterface()
{
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_cUIState);
#ifdef SKIP_ASM
/**
 * Constructs a UI state for an engine.
 *
 * Links the list node to itself, installs the vtable cUIState_vtbl, clears the hash name (+0xC), stores @p engine (+0x10),
 * sets the current controller to -1 (+0x14), the controller bits to 0xF (+0x15) and the attribute word (+0x1C) to 0x218
 * (visible, first time, mode 2), clears the parent (+0x20), constructs the screen list (+0x24), clears the screen
 * (+0x40) and sets the user number to -1 (+0x44).
 *
 * @param engine  the UI engine
 * @return @p self
 */
#if RETAIL_VTABLES
extern "C" void* cUIState_cUIState(cUIState* self, cUIEngine* engine)
{
    self->mpNext = (cListNode*)self;
    self->mpPrev = (cListNode*)self;
    VPTR_OF(cListNode, self) = cUIState_vtbl;
    self->mHashName = 0;
    self->mpEngine = engine;
    self->mCurrentCtrl = -1;
    self->mCtrlBits = 0xF;
    *(short*)&self->mAttrState = 536;
    self->mpParentState = 0;
    cList_cList(&self->mScreens);
    self->mpScreen = 0;
    self->mUserNum = -1;
    return ((void*)self);
}
#else
/**
 * Constructs a top-level UI state for @p engine: the list node links to itself, no hash name, parent state or
 * screen, no current controller with every controller bit set, the tAttrState word (visible, first time, mode 2),
 * an empty screen list and no user.
 *
 * @param engine  the UI engine
 */
cUIState::cUIState(cUIEngine* engine)
{
    mHashName = 0;
    mpEngine = engine;
    mCurrentCtrl = -1;
    mCtrlBits = 0xF;
    new (&mAttrState) tAttrState;
    mpParentState = 0;
    mpScreen = 0;
    mUserNum = -1;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_cUIState1);
#ifdef SKIP_ASM
/**
 * Constructs a UI state for an engine with a parent state.
 *
 * The same as cUIState_cUIState except that the parent (+0x20) is @p parentState.
 *
 * @param engine  the UI engine
 * @param parentState  the parent state
 * @return @p self
 */
#if RETAIL_VTABLES
void* cUIState::cUIState1(int engine, int parentState)
{
    mpNext = (cListNode*)this;
    mpPrev = (cListNode*)this;
    VPTR_OF(cListNode, this) = cUIState_vtbl;
    mHashName = 0;
    mpEngine = (cUIEngine*)engine;
    mCurrentCtrl = -1;
    mCtrlBits = 0xF;
    *(short*)&mAttrState = 536;
    mpParentState = (cUIState*)parentState;
    cList_cList(&mScreens);
    mpScreen = 0;
    mUserNum = -1;
    return ((void*)this);
}
#else
/**
 * Constructs a UI state under @p parent (the symbol cUIState_cUIState1): as cUIState(engine), with the parent state
 * set.
 *
 * @param engine  the UI engine
 * @param parent  the parent state
 */
cUIState::cUIState(cUIEngine* engine, cUIState* parent)
{
    mHashName = 0;
    mpEngine = engine;
    mCurrentCtrl = -1;
    mCtrlBits = 0xF;
    new (&mAttrState) tAttrState;
    mpParentState = parent;
    mpScreen = 0;
    mUserNum = -1;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uistate", _$_8cUIState);
#ifdef SKIP_ASM
extern "C" void cUIState__cUIState(cUIState* self, int flags) __asm__("_$_8cUIState");

/**
 * Destroys a UI state: destroys its screen list and list nodes, then frees it when bit 0 of @p flags is set.
 *
 * It is a slot of the cUIState vtable cUIState_vtbl and the base destructor the state classes' destructors call. It
 * stays a C function under g++'s name: as ~cUIState() with inline ~cList() / ~cListNode() g++ keeps the screen
 * list's address in a register for the inlined member destructors, where retail addresses them from the state.
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
#if RETAIL_VTABLES
extern "C" void cUIState__cUIState(cUIState* self, int flags)
{
    VPTR_OF(cListNode, self) = cUIState_vtbl;
    self->mScreens.destroyList();
    VPTR_OF(cList, &self->mScreens) = cList_vtbl;
    self->mScreens.destroyList();
    VPTR_OF(cListNode, &self->mScreens.mEnd) = cListNode_vtbl;
    self->mScreens.mEnd.destroyListNode();
    VPTR_OF(cListNode, &self->mScreens.mStart) = cListNode_vtbl;
    cListNode_destroyListNode((char*)&self->mScreens);
    VPTR_OF(cListNode, self) = cListNode_vtbl;
    self->destroyListNode();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a UI state: destroys the screens in its list; the list itself and the list node are then destroyed by
 * their own destructors.
 */
cUIState::~cUIState()
{
    mScreens.destroyList();
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers (the state
 * classes' destructors still written as C).
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void cUIState__cUIState(cUIState* self, int flags)
{
    self->cUIState::~cUIState();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */


//100%
INCLUDE_ASM("ui/uistate", cUIState_setCtrlBitsByCtrlIndex);
#ifdef SKIP_ASM
/**
 * Sets controller bit @p bit of a UI state's controller mask (+0x15), or all 8 bits when @p bit is negative.
 *
 * Nothing in the retail code references it.
 *
 * @param bit  the controller index, or -1 for all
 */
void cUIState::setCtrlBitsByCtrlIndex(signed char bit)
{
    if (bit < 0) {
        mCtrlBits = 0xFFU;
        return;
    }
    mCtrlBits = (unsigned char) ((mCtrlBits) | ((int) (0x01000000 << bit) >> 0x18));
}
#endif
//100%
INCLUDE_ASM("ui/uistate", cUIState_clearCtrlBits);
#ifdef SKIP_ASM
/**
 * Clears controller bit @p bit of a UI state's controller mask (+0x15).
 *
 * Nothing in the retail code references it.
 *
 * @param bit  the controller index
 */
void cUIState::clearCtrlBits(signed char bit)
{
    signed char mask = ~(1 << bit);
    mCtrlBits &= mask;
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_onDestroyScreen__FPv);
#ifdef SKIP_ASM
/**
 * Destroys all screens of a UI state by destroying its screen list (mScreens, +0x24) with cList_destroyList().
 */
void cUIState::onDestroyScreen()
{
    mScreens.destroyList();
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_onGainFocus);
#ifdef SKIP_ASM
/**
 * Gives a UI state focus by focusing its first screen's root group (slot 13).
 *
 * On Tour passes the previous state; this build's declaration drops it.
 */
void cUIState::onGainFocus(cUIState*)
{
    cUIScreen* n = (cUIScreen*)mScreens.first();
    if (((void*)n) != 0) {
        onMenuGainFocus(&n->mRootGroup);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_onInputAlways__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base UI state's onInputAlways has an empty body.
 */
void cUIState::onInputAlways(cUIInput*)
{
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_onUpdate);
#ifdef SKIP_ASM
/**
 * Base per-frame update of a UI state: routes controller input to the state and its screens.
 *
 * For controller index 0 and 1 (stored at +0x14 while running, -1 after) it refreshes the input object through its
 * virtual slot 44 and, when button 45 is down and either button 41 or button 40 with the controller enabled in the mask
 * at +0x15 is down, offers the input to onInputBegin; if that does not consume it, each screen in the list at +0x24
 * with its enabled bit set gets it through its onInput until one uses it. onInputAlways is then called and the loop
 * stops.
 */
void cUIState::onUpdate()
{
    int mask = (signed char)mCtrlBits;
    cUIInput* input = (cUIInput*)((char*)mpEngine->mpInput);
    mCurrentCtrl = 0;
    do {
        input->setPadNum(mCurrentCtrl);
        if (input->isActive()) {
            if (input->getKeyReady() || (input->keyPressed() && (mask & 1))) {
                if (!onInputBegin(input)) {
                    cUIScreen* n = (cUIScreen*)mScreens.first();
                    if (((char*)n) != 0) {
                        do {
                            if (n->mAttrScreen & 1) {
                                if (n->onInput(input)) break;
                            }
                            n = (cUIScreen*)n->mpNext;
                        } while (!n->isSentinel());
                    }
                }
                onInputAlways(input);
                break;
            }
        }
        mask >>= 1;
    } while (++mCurrentCtrl < 2);
    mCurrentCtrl = -1;
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_onMenuGainFocus);
#ifdef SKIP_ASM
/**
 * Default handling when a state's menu group gains focus: gives the group focus.
 *
 * Calls virtual slot 7 of @p obj with 1.
 *
 * @param obj  the menu group gaining focus (On Tour pRootGroup)
 */
void cUIState::onMenuGainFocus(cUIGroup*obj)
{
    obj->setFocus(1);
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_onRender2D);
#ifdef SKIP_ASM
struct cListNode;


/**
 * Base 2D render of a UI state: draws each of its visible screens.
 *
 * If the screen list at +0x24 is not empty, calls virtual slot 14 (cUIState_onPreRender2D) and then each screen whose
 * visible bit (bit 6 of +0x54) is set is drawn through the virtual slot 17 of its object at +0x40 with (0.0f, 0.0f).
 */
void cUIState::onRender2D()
{
    cUIScreen* n = (cUIScreen*)mScreens.first();
    if (((void*)n) != 0) {
        onPreRender2D();
        do {
            char* obj = (char*)&n->mRootGroup;
            if (n->mRootGroup.mAttr.isVisible()) {
#if RETAIL_VTABLES
                sVEntry<void(void*, float, float)>* vt2 = (sVEntry<void(void*, float, float)>*)VPTR_OF(cListNode, &n->mRootGroup);
                vt2[17].fn(vthis(obj, vt2[17]), 0.0f, 0.0f);
#else
                n->mRootGroup.render2D(0.0f, 0.0f);
#endif /* RETAIL_VTABLES */
            }
            n = (cUIScreen*)((void*)n->mpNext);
        } while (!n->isSentinel());
    }
}
#endif

struct cListNode;

//100%
INCLUDE_ASM("ui/uistate", cUIState_addScreen);
#ifdef SKIP_ASM
/**
 * Appends a screen to the UI state's screen list (mScreens, +0x24).
 *
 * @param node  the screen to add (On Tour cUIScreen* pScreen)
 */
void cUIState::addScreen(cUIScreen* node)
{
    mScreens.addToEnd(node);
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_hideScreens);
#ifdef SKIP_ASM
struct cListNode;

struct sVEntry_cUIState_hideScreens {
    short delta;
    short index;
    void (*fn)(void*, int);
};

/**
 * Hides a UI state's active screens: calls virtual slot 9 with 0 on each screen in its list (+0x24) whose flag bit 6 is
 * set.
 *
 * Nothing in the retail code references it.
 */
void cUIState::hideScreens()
{
    cUIScreen* n = (cUIScreen*)mScreens.first();
    if (((void*)n) != 0) {
        do {
            char* obj = (char*)&n->mRootGroup;
            if (n->mRootGroup.mAttr.isVisible()) {
#if RETAIL_VTABLES
                sVEntry_cUIState_hideScreens* vt = (sVEntry_cUIState_hideScreens*)VPTR_OF(cListNode, &n->mRootGroup);
                vt[9].fn(vthis(obj, vt[9]), 0);
#else
                n->mRootGroup.setVisible(0);
#endif /* RETAIL_VTABLES */
            }
            n = (cUIScreen*)((void*)n->mpNext);
        } while (!n->isSentinel());
    }
}
#endif
//100%
INCLUDE_ASM("ui/uistate", cUIState_showScreens);
#ifdef SKIP_ASM
struct cListNode;

struct sVEntry_cUIState_showScreens {
    short delta;
    short index;
    void (*fn)(void*, int);
};

/**
 * Shows a UI state's active screens: calls virtual slot 9 with 1 on each screen in its list (+0x24) whose flag bit 6 is
 * set.
 *
 * Nothing in the retail code references it.
 */
void cUIState::showScreens()
{
    cUIScreen* n = (cUIScreen*)mScreens.first();
    if (((void*)n) != 0) {
        do {
            char* obj = (char*)&n->mRootGroup;
            if (n->mRootGroup.mAttr.isVisible()) {
#if RETAIL_VTABLES
                sVEntry_cUIState_showScreens* vt = (sVEntry_cUIState_showScreens*)VPTR_OF(cListNode, &n->mRootGroup);
                vt[9].fn(vthis(obj, vt[9]), 1);
#else
                n->mRootGroup.setVisible(1);
#endif /* RETAIL_VTABLES */
            }
            n = (cUIScreen*)((void*)n->mpNext);
        } while (!n->isSentinel());
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uistate", cUIState_updateScreens);
#ifdef SKIP_ASM
/**
 * Updates every screen of the UI state with cUIScreen_update(), in list order.
 */
void cUIState::updateScreens()
{
    cUIScreen* n = (cUIScreen*)mScreens.first();
    if (((void*)n) != 0) {
        do {
            n->update();
            n = (cUIScreen*)((void*)n->mpNext);
        } while (!n->isSentinel());
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_hideObjSafe);
#ifdef SKIP_ASM
struct cList;
struct cListNode;
cListNode* cList_first(cList*) __asm__("cList_first__FP5cList");


/**
 * Hides a named object on the UI state's screens, doing nothing when no screen has it.
 *
 * Searches the screens in order for an object with the name's hash and calls its virtual setVisible(0) (slot 9)
 * on the first one found.
 *
 * @param name  the object's name
 */
void cUIState::hideObjSafe(char* name)
{
    cListNode* n = mScreens.first();
    if (n != 0) {
        do {
            cUIThing* obj = (cUIThing*)((cUIScreen*)n)->getObjectByHashName(GetHashValue32(name));
            if (((void*)obj) != 0) {
                obj->setVisible(0);
                return;
            }
            n = n->mpNext;
        } while (!n->isSentinel());
    }
}
#endif

//100%
INCLUDE_ASM("ui/uistate", cUIState_showObjSafe);
#ifdef SKIP_ASM
struct cListNode;


/**
 * Shows a named object on the UI state's screens, doing nothing when no screen has it.
 *
 * Searches the screens in order for an object with the name's hash and calls its virtual setVisible(1) (slot 9)
 * on the first one found.
 *
 * @param name  the object's name
 */
void cUIState::showObjSafe(char* name)
{
    cListNode* n = mScreens.first();
    if (n != 0) {
        do {
            cUIThing* obj = (cUIThing*)((cUIScreen*)n)->getObjectByHashName(GetHashValue32(name));
            if (((void*)obj) != 0) {
                obj->setVisible(1);
                return;
            }
            n = n->mpNext;
        } while (!n->isSentinel());
    }
}
#endif
