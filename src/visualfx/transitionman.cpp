#include "common.h"
#include "pc_hook.h"
#include "minmax.h"
#include "camera/camera.h"
#include "util/surfprop.h"
#include "render/particle.h"
#include "main/gameviewman.h"
#include "bx/appman.h"
#include "visualfx/snowfall.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "be/beintnewrace.h"
#include "placementnew.h" // cSnowFall's snow boxes, built in place in cMemMan_alloc blocks
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rideranim.h"
#include "visualfx/splashfx.h"
#include "worldpainter/worldpainterman.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
static inline float wakeClampE058(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", __14cTransitionManii);
#ifdef SKIP_ASM
/**
 * Constructs the screen transition manager for one view.
 *
 * Runs the cObjNode constructor with the bucket and the cScriptObjTransition one on its script part (+0x10), stores
 * the view index, zeroes the transition fields, frees the screen-grab handle (texture id -1), then frees the
 * transition object buffers (cTransitionObj::InitializeBuffers) and registers the script object (InitScriptObject).
 *
 * @param bucket  object bucket for the node (On Tour bucket)
 * @param viewIndex  the view it serves (On Tour viewIndex)
 */
cTransitionMan::cTransitionMan(int bucket, int viewIndex) : cObjNode(bucket)
{
    mViewIndex = viewIndex;
    mNumPause = 0;
    mbPlayingTransition = 0;
    mTransitionIn = 0;
    mTransitionOut = 0;
    mUsingScreenGrab = 0;
    mRequestingScreenGrab = 0;
    mScreenGrabHandle.mMemory = 0;
    mExternalTimePercentage = 0;
    mCurrentInitiator = eTransitionInitiator_Invalid;
    mRequestingDelete = 0;
    mRequestDeleteFrame = 0;
    mScreenGrabHandle.mTextureId = tScreenGrabHandle::kNoScreenGrab;
    cTransitionObj::InitializeBuffers();
    InitScriptObject();
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", _$_14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Destroys a transition manager: ends the transition and releases its held texture.
 *
 * A screen grab still waiting for release (mRequestingDelete) goes back through the graphics manager
 * (RemoveScreenGrabTexture). It then deregisters the script object (DeInitScriptObject) through the script-part
 * pointer it took first; g++ runs the cScriptObjTransition / cScriptObject and cObjNode destructors after the body.
 */
cTransitionMan::~cTransitionMan()
{
    cScriptObjTransition* scriptObject = this;
    EndTransition();
    if (mRequestingDelete != 0) {
        cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
        obj->RemoveScreenGrabTexture(mScreenGrabHandle);
        mRequestingDelete = 0;
    }
    scriptObject->DeInitScriptObject();
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", cTransitionMan_StartTransition);
#ifdef SKIP_ASM
extern "C" void EndTransition__14cTransitionMan(cTransitionMan* self);

/**
 * Starts a screen transition made of an in part, a hold and an out part.
 *
 * If a transition is active (+0x44) it is ended first (cTransitionMan::EndTransition). The initiator goes to +0x78 and the external
 * time pointer to +0x70. With a screen grab, a 0x100 x 0x100 grab texture is requested through the graphics manager's
 * virtual slot 59 if the handle at +0x6C is unset; if it stays unset, both transition objects are deleted and the
 * call fails. Otherwise the objects (+0x4C, +0x50) and times (+0x54..+0x5C) are stored and the
 * transition is marked active from time 0.
 *
 * @param initiator  who started it (On Tour initiator)
 * @param transitionIn  transition object for the in part, or 0 (On Tour transitionIn)
 * @param transitionOut  transition object for the out part, or 0 (On Tour transitionOut)
 * @param inTime  length of the in part (On Tour inTime)
 * @param holdTime  length of the hold (On Tour holdTime)
 * @param outTime  length of the out part (On Tour outTime)
 * @param useScreenGrab  nonzero to grab the screen as the transition's texture (On Tour useScreenGrab)
 * @param externalTimePercentage  optional float that drives the progress from outside (On Tour externalTimePercentage)
 * @return true when the transition started, false when the screen grab could not be set up
 */
bool cTransitionMan::StartTransition(int initiator, cTransitionObj* transitionIn, cTransitionObj* transitionOut,
                                     float inTime, float holdTime, float outTime, bool useScreenGrab,
                                     float* externalTimePercentage)
{
    if (mbPlayingTransition != 0) {
        EndTransition();
    }
    mCurrentInitiator = initiator;
    mExternalTimePercentage = externalTimePercentage;
    if (useScreenGrab != 0) {
        if (mRequestingDelete != 0) {
            mRequestingDelete = 0;
        }
        char* ref = (char*)&mScreenGrabHandle;
        if (~mScreenGrabHandle.mTextureId == 0) {
            cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
            obj->CreateScreenGrabTexture(*(tScreenGrabHandle*)ref, 0x100, 0x100);
            if (~mScreenGrabHandle.mTextureId == 0) {
                delete transitionIn;
                delete transitionOut;
                return false;
            }
        }
    }
    mTransitionIn = transitionIn;
    mTransitionOut = transitionOut;
    mfInTime = inTime;
    mfHoldTime = holdTime;
    mfOutTime = outTime;
    mbPlayingTransition = 1;
    mfCurrentTime = 0.0f;
    mUsingScreenGrab = useScreenGrab;
    if (useScreenGrab != 0) {
        mRequestingScreenGrab = 1;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", StartTransitionIn__14cTransitionManiP14cTransitionObjff);
#ifdef SKIP_ASM
/**
 * Starts a transition with only an in-object: cTransitionMan_StartTransition with no out-object, no out time and no
 * screen grab.
 *
 * Nothing in the retail code references it.
 *
 * @param initiator  the initiator
 * @param transitionIn  the transition object to play in
 * @param inTime  the in time
 * @param holdTime  the hold time
 */
void cTransitionMan::StartTransitionIn(int initiator, cTransitionObj* transitionIn, float inTime, float holdTime)
{
    StartTransition(initiator, transitionIn, 0, inTime, holdTime, 0.0f, false, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionman", StartTransitionOut__14cTransitionMan20eTransitionInitiatorP14cTransitionObjf);
#ifdef SKIP_ASM
/**
 * Starts the out part of a screen transition, or adds it to the transition already running.
 *
 * When no transition is active it calls cTransitionMan_StartTransition with only an out object and @p outTime as the out time. Otherwise it
 * stores @p transition as the out object (+0x50) and @p outTime as the out time (+0x5C) and returns 1.
 *
 * @param initiator  who started it (On Tour initiator)
 * @param transition  transition object for the out part (On Tour transition)
 * @param outTime  length of the out part (On Tour outTime)
 * @return cTransitionMan_StartTransition's result, or 1 when added to a running transition
 */
int cTransitionMan::StartTransitionOut(eTransitionInitiator initiator, cTransitionObj* transition, float outTime)
{
    if (mbPlayingTransition == 0) {
        return StartTransition(initiator, 0, transition, 0.0f, 0.0f, outTime, false, 0);
    }
    mTransitionOut = transition;
    mfOutTime = outTime;
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionman", StartTransitionScreenGrab__14cTransitionMan20eTransitionInitiatorP14cTransitionObjfPf);
#ifdef SKIP_ASM
/**
 * Starts a transition that plays out over a grab of the current screen.
 *
 * Calls cTransitionMan_StartTransition with no in object, @p transition as the out object, zero in and hold times, @p transitionTime as the out time, the
 * screen grab on and @p externalTimePercentage as the external time pointer.
 *
 * @param initiator  who started it (On Tour initiator)
 * @param transition  transition object to play (On Tour transition)
 * @param externalTimePercentage  optional float that drives the progress from outside (On Tour externalTimePercentage)
 * @param transitionTime  length of the transition (On Tour transitionTime)
 */
void cTransitionMan::StartTransitionScreenGrab(eTransitionInitiator initiator, cTransitionObj* transition,
                                               float transitionTime, float* externalTimePercentage)
{
    StartTransition(initiator, 0, transition, 0.0f, 0.0f, transitionTime, true, externalTimePercentage);
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", EndTransition__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Ends the current transition: deletes its in and out objects and resets the transition state.
 *
 * Does nothing unless a transition is active (+0x44). Clears +0x44 and the pause count (+0x40), deletes the in (+0x4C)
 * and out (+0x50) objects and clears both pointers and +0x70. When a screen-grab handle is held (+0x6C not -1) it sets +0x7C, stores GrMan virtual slot 114's result at
 * +0x80 and clears +0x60 and +0x64. Finally clears +0x78. Script commands, the rider and AI code,
 * cTransitionMan::update and cTransitionMan::OnEndObjectUse call it.
 */
void cTransitionMan::EndTransition()
{
    if (mbPlayingTransition != 0) {
        mbPlayingTransition = 0;
        mNumPause = 0;
        delete mTransitionIn;
        mTransitionIn = 0;
        delete mTransitionOut;
        mTransitionOut = 0;
        mExternalTimePercentage = 0;
        if (~mScreenGrabHandle.mTextureId != 0) {
            cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
            mRequestingDelete = 1;
            mRequestDeleteFrame = obj->getCurrentFrameCount();
            mRequestingScreenGrab = 0;
            mUsingScreenGrab = 0;
        }
        mCurrentInitiator = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", PauseTransition__14cTransitionManb);
#ifdef SKIP_ASM
/**
 * Counts a pause or resume request for the running transition.
 *
 * With no transition active (+0x44) it clears the pause count (+0x40). Otherwise @p up increments it and a zero @p up
 * decrements it when positive. tNISList::DoPause calls it on the transition manager.
 *
 * @param up  nonzero to pause, zero to resume
 */
void cTransitionMan::PauseTransition(bool up)
{
    if (mbPlayingTransition == 0) {
        mNumPause = 0;
        return;
    }
    if (up) {
        mNumPause += 1;
        return;
    }
    if (mNumPause != 0) {
        mNumPause -= 1;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", GetTransitionTimeLeft__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns the time left in the running transition: in + hold + out time (+0x54, +0x58, +0x5C) minus the elapsed time
 * (+0x48), not below 0.
 *
 * Returns 0 with no transition active (+0x44). tNISList::PlayNextScript uses it as the cut-scene fade time.
 *
 * @return the remaining time in seconds
 */
float cTransitionMan::GetTransitionTimeLeft()
{
    if (mbPlayingTransition == 0) {
        return 0.0f;
    }
    float remaining = mfInTime + mfHoldTime
            + mfOutTime - mfCurrentTime;
    if (remaining < 0.0f) {
        return 0.0f;
    }
    return remaining;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", update__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Advances a screen transition's clock and ends it once the fade in, hold and fade out are over.
 *
 * A held texture is released once graphics slot 114 (probably the frame count) is 3 past +0x80. While active
 * (+0x44) and not paused (+0x40), the time (+0x48) is set from +0x3C when +0x18 is positive, from a tracked
 * value (+0x70) times the total length, or else advanced by one frame (1 / frame rate).
 */
void cTransitionMan::update()
{
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (mRequestingDelete != 0) {
        if (ctx->getCurrentFrameCount() - mRequestDeleteFrame >= 3) {
            ctx->RemoveScreenGrabTexture(mScreenGrabHandle);
            mRequestingDelete = 0;
        }
    }
    if (mbPlayingTransition == 0) return;
    if (mNumPause != 0) return;
    if (mInUse > 0) {
        mfCurrentTime = mInfo.currTime;
    } else if (mExternalTimePercentage != 0) {
        mfCurrentTime = *mExternalTimePercentage * (mfInTime + mfHoldTime + mfOutTime);
    } else {
        mfCurrentTime += 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    }
    if (mfInTime + mfHoldTime + mfOutTime <= mfCurrentTime) {
        EndTransition();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", render__14cTransitionMan);
#ifdef SKIP_ASM
static inline void rsSetA47E8(cPS2GraphicsMan* ctx, int mask, int shift, int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[1] = (((int)(ctx->m_pCurrentDrawState)->m_bitGroups[1]) & ~mask) | ((v << shift) & mask);
}

static inline void rsSetB47E8(cPS2GraphicsMan* ctx, int mask, int shift, int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[2] = (((int)(ctx->m_pCurrentDrawState)->m_bitGroups[2]) & ~mask) | ((v << shift) & mask);
}

static inline void rsSet047E8(cPS2GraphicsMan* ctx, int mask, int shift, int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[0] = (((int)(ctx->m_pCurrentDrawState)->m_bitGroups[0]) & ~mask) | ((v << shift) & mask);
}

static inline int fadeTex47E8(cTransitionMan* self)
{
    return self->mScreenGrabHandle.mTextureId;
}

/**
 * Draws a full-screen transition for its rider's view: the first overlay fading in, then the second fading
 * out.
 *
 * The overlay object's virtual slot 2 draws it with the alpha, over a 640 x 480 screen. The pending texture
 * is released when the hold ends. At an alpha of 0.93 or more it also resets the world painter
 * (cWorldPainterMan::reset).
 */
void cTransitionMan::render()
{
    if (mViewIndex != (int)SSXApp->Game->ViewMan->m_uiCurrentView) {
        return;
    }
    FigureOutTransitionUVs();
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (mbPlayingTransition == 0) {
        return;
    }
    float curTime = mfCurrentTime;
    if (mRequestingScreenGrab != 0 && mfInTime + mfHoldTime <= curTime) {
        ctx->TakeScreenGrab(mScreenGrabHandle);
        mRequestingScreenGrab = 0;
    }
    cTransitionObj* transition;
    float alpha;
    if (mTransitionIn == 0) {
        alpha = 1.0f - (curTime - mfHoldTime) / mfOutTime;
        transition = mTransitionOut;
    } else if (curTime < mfInTime || mTransitionOut == 0) {
        alpha = curTime / mfInTime;
        transition = mTransitionIn;
    } else if (curTime < mfInTime + mfHoldTime) {
        alpha = 1.0f;
        transition = mTransitionIn;
    } else {
        alpha = 1.0f - (curTime - (mfInTime + mfHoldTime)) / mfOutTime;
        transition = mTransitionOut;
    }
    float clamped = wakeClampE058(alpha, 0.0f, 1.0f);
    if (clamped >= 0.93f) {
        cWorldPainterMan::reset();
    }
    PC_HOOK(transition_alpha, this, &clamped); // PC: the online pre-race's start shown (pc/net/prerace.cpp)
    (ctx->m_pCurrentDrawState)[1] = (ctx->m_pCurrentDrawState)[0];
    ctx->m_pCurrentDrawState++;
    ctx->PushViewport();
    ctx->PushView();
    ctx->IdentityView();
    ctx->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    rsSetB47E8(ctx, 0x3E0, 5, 8);
    rsSetA47E8(ctx, 0x400000, 22, 1);
    rsSetA47E8(ctx, 0x1800000, 23, 2);
    rsSetA47E8(ctx, 0x300000, 20, 0);
    rsSetA47E8(ctx, 0xFF000, 12, 20);
    rsSetA47E8(ctx, 0x7C, 2, 5);
    rsSet047E8(ctx, 0xC, 2, 3);
    rsSetA47E8(ctx, 0x3, 0, 2);
    rsSetB47E8(ctx, 0x1FFFFC00, 10, 0);
    if (mUsingScreenGrab != 0) {
        ctx->m_pCurrentDrawState->m_textureState.m_texid[0] = fadeTex47E8((this));
    } else {
        ctx->m_pCurrentDrawState->m_textureState.m_texid[0] = -1;
    }
    if (mUsingScreenGrab == 0 || mRequestingScreenGrab == 0) {
        transition->Draw(clamped);
    }
    ctx->PopView();
    ctx->PopViewport();
    ctx->m_pCurrentDrawState--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionman", OnStartObjectUse__14cTransitionMani);
#ifdef SKIP_ASM
/**
 * Starts the transition a script object describes when a player starts using it.
 *
 * Runs cScriptObject's OnStartObjectUse on the script part first. For a transition (mInfo.transition) other than
 * CrossFade (7) it makes an in and an out object with cSSXScriptEngine::MakeTransitionObject and starts a transition
 * (initiator NIS) with the info's out, hold and in times. CrossFade starts a screen-grab transition with one object
 * and the out time. The info's clock (mInfo.currTime) is then copied to mfCurrentTime.
 *
 * @param playerID  the player starting the transition (passed on to cScriptObject)
 */
void cTransitionMan::OnStartObjectUse(int playerID)
{
    tScriptObjTransitionInfo* transitionInfo = (&mInfo);
    cScriptObjTransition::OnStartObjectUse(playerID);
    if (mInfo.transition != keScriptTransition_CrossFade) {
        cTransitionObj* transitionIn = (cTransitionObj*)ScriptEngine->MakeTransitionObject(mInfo.transition,
                mInfo.transitionColour);
        cTransitionObj* transitionOut = (cTransitionObj*)ScriptEngine->MakeTransitionObject(mInfo.transition,
                mInfo.transitionColour);
        StartTransition(2, transitionIn, transitionOut, mInfo.outTime, mInfo.holdTime, mInfo.inTime, false, 0);
    } else {
        StartTransitionScreenGrab(
                eTransitionInitiator_NIS, (cTransitionObj*)ScriptEngine->MakeTransitionObject(7,
                        mInfo.transitionColour), mInfo.outTime, 0);
    }
    mfCurrentTime = transitionInfo->currTime;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", OnEndObjectUse__14cTransitionMani);
#ifdef SKIP_ASM
/**
 * Ends the transition when a player stops using the transition script object.
 *
 * Runs cScriptObject's OnEndObjectUse on the script part, then EndTransition. It sits in the cScriptObjTransition
 * part's vtable (cTransitionMan_cScriptObjTransition_vtbl) right after cTransitionMan::OnStartObjectUse.
 *
 * @param playerID  the player that stops using it (passed on to cScriptObject)
 */
void cTransitionMan::OnEndObjectUse(int playerID)
{
    cScriptObjTransition::OnEndObjectUse(playerID);
    EndTransition();
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", IsTransitionPending__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns whether both screen-grab flags (+0x60 and +0x64) are set.
 *
 * It fills a slot that the base cScriptObjTransition vtable leaves pure (__pure_virtual), in the transition manager's
 * vtable cTransitionMan_cScriptObjTransition_vtbl.
 *
 * @return 1 when both flags are set, otherwise 0
 */
int cTransitionMan::IsTransitionPending()
{
    int result = 0;
    if (mUsingScreenGrab != 0) {
        result = mRequestingScreenGrab != 0;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", InitializeBuffers__14cTransitionObj);
#ifdef SKIP_ASM
/**
 * Marks every transition object buffer as free.
 *
 * Clears the four in-use flags at cTransitionObj::mbBufferUsed.
 */
void cTransitionObj::InitializeBuffers()
{
    int i;
    for (i = 0; i < 4; i++) {
        cTransitionObj::mbBufferUsed[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", __nw__14cTransitionObjUi);
#ifdef SKIP_ASM
struct sWakePoolEntry {
    char data[0x64];
};

// same object as the unit's later `extern sWakeSlot cTransitionObj_mBuffer[]` (0x64-byte slots)
extern sWakePoolEntry D_wakePool[] __asm__("cTransitionObj_mBuffer");
extern sWakePoolEntry* cTransitionObj_operator_new_no_warnings;

/**
 * Allocates a transition object from the fixed pool of four buffers.
 *
 * Returns the first buffer of cTransitionObj_mBuffer whose in-use flag in cTransitionObj::mbBufferUsed is clear,
 * marking it used, or the pointer in cTransitionObj_operator_new_no_warnings when all four are taken.
 *
 * @param size  the object's size (unused: every buffer holds 0x64 bytes)
 * @return the buffer for the new object
 */
void* cTransitionObj::operator new(unsigned int size)
{
    for (int i = 0; i < 4; i++) {
        if (cTransitionObj::mbBufferUsed[i] == 0) {
            cTransitionObj::mbBufferUsed[i] = 1;
            return &D_wakePool[i];
        }
    }
    return cTransitionObj_operator_new_no_warnings;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", cTransitionObj_operator_delete);
#ifdef SKIP_ASM
struct sWakeSlot {
    char pad[0x64];
};

extern sWakeSlot cTransitionObj_mBuffer[];

/**
 * Returns a transition object's buffer to the fixed pool.
 *
 * Ignores null. Otherwise finds which of the four cTransitionObj_mBuffer buffers @p memory is and clears its in-use flag; any other
 * pointer is ignored.
 *
 * @param memory  the object's memory (On Tour memory)
 */
void cTransitionObj::operator delete(void* memory)
{
    int i;
    if (memory == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (&cTransitionObj_mBuffer[i] == memory) {
            cTransitionObj::mbBufferUsed[i] = 0;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", __14cTransitionObj);
#ifdef SKIP_ASM
/**
 * Constructs a transition object; g++ installs cTransitionObj_vtbl.
 *
 * The wipe and circle constructors (cWipe_TObj::cWipe_TObj, cCircle_TObj::cCircle_TObj, cCircle_TObj::cCircle_TObj)
 * and the inline cFade_TObj one run it as the base constructor.
 */
cTransitionObj::cTransitionObj()
{
}
#endif
