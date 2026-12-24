#include "common.h"
#include "vtable.h"
#include "sound/ssxaudio.h"
#include "ui/uiscreen.h"
#include "fe/festatetransition.h"
#include "fe/festatetitle.h"
#include "placementnew.h"
#include "ui/uiengine.h"

//100%
INCLUDE_ASM("fe/festatetransition", cFEStateBackground_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

/**
 * Creates the front end's background screen ("snowanim") and plays its first frame.
 */
void cFEStateBackground::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("snowanim"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatetransition", cFEStateTransition_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

/**
 * Creates the transition state's two screens, "transition" and "whitefade".
 */
void cFEStateTransition::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIEngine* engine2;
    mpSnow = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("transition"), 0);
    engine2 = mpEngine;
    mpWhite = (cUIScreen*)engine2->addScreenByHashName(this, GetHashValue32("whitefade"), 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatetransition", cFEStateTransition_onScreenEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

/**
 * Tracks a transition animation: "start" sets the state's busy flag (8) and the screen's 0x40 flag, "end"
 * clears them.
 *
 * @param screen  the screen that sent the event
 * @param id  the event's label hash
 * @return 0
 */
bool cFEStateTransition::onScreenEvent(cUIScreen* screen, unsigned int id)
{
    int eventHash1 = GetHashValue32("end");
    int eventHash2 = GetHashValue32("start");
    if (id == eventHash1) {
        mAttrState &= ~8;
        screen->mRootGroup.mAttr.mVisible = false;
    } else if (id == eventHash2) {
        mAttrState |= 8;
        screen->mRootGroup.mAttr.mVisible = true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatetransition", cFEStateTransition_handleEvent);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();

/**
 * Starts one of the two transition animations on request.
 *
 * For @p which 0 it marks the screen at +0x48 (its word +0x54 |= 0x40), plays it from frame 0 and plays menu sound
 * 15; for 1 it does the same with the screen at +0x4C, without a sound. Always returns 0.
 *
 * @param which  the event id (On Tour: int msg); only 0 and 1 do anything
 * @return 0
 */
int cFEStateTransition::handleEvent(int which, void*)
{
    if (which == 0) {
        cUIScreen* screen = mpSnow;
        if (screen != 0) {
            screen->mRootGroup.mAttr.mVisible = true;
            mpSnow->playFrame(0, 0);
            cAudioInterface_bxAudio()->MenuSound(keMenuSoundType_SnowSwoosh);
        }
    } else if (which == 1) {
        cUIScreen* screen = mpWhite;
        if (screen != 0) {
            screen->mRootGroup.mAttr.mVisible = true;
            mpWhite->playFrame(0, 0);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatetransition", cFEStateTitle_cFEStateTitle1);
#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self);
extern void* cFEStateTitle_vtbl[];

/**
 * Constructs the title-screen state (allocated as "cFEStateTitle", 76 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState; the engine argument reaches it untouched in the second argument
 * register), stores cFEStateTitle_vtbl, clears +0x48 (On Tour mNumTicksIdle) and sets mHashName to 0.
 *
 * @param engine  the UI engine (on the PS2 it reaches cUIState's constructor in its register)
 * @return @p self
 */
void* cFEStateTitle::cFEStateTitle1(cUIEngine* engine)
{
#if RETAIL_VTABLES
    cUIState_cUIState(this);
    VPTR_OF(cListNode, this) = cFEStateTitle_vtbl;
    mNumTicksIdle = 0;
    mHashName = 0;
    return ((void*)this);
#else
    return new (this) cFEStateTitle(engine);
#endif /* RETAIL_VTABLES */
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: constructs the title-screen state: no idle ticks yet, state id 0.
 *
 * @param engine  the UI engine
 */
cFEStateTitle::cFEStateTitle(cUIEngine* engine) : cFEState(engine)
{
    mNumTicksIdle = 0;
    mHashName = 0;
}
#endif /* !RETAIL_VTABLES */

