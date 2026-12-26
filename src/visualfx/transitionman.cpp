#include "common.h"
#include "pc_hook.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"
#include "scripter/ssxscriptengine.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "worldpainter/worldpainterman.h"

//100%
INCLUDE_ASM("visualfx/transitionman", __14cTransitionManii);
#ifdef SKIP_ASM
cTransitionMan::cTransitionMan(int bucket, int viewIndex) : cObjNode(bucket)
{
    mViewIndex = viewIndex;
    mNumPause = 0;
    mbPlayingTransition = false;
    mTransitionIn = 0;
    mTransitionOut = 0;
    mUsingScreenGrab = false;
    mRequestingScreenGrab = false;
    mScreenGrabHandle.mMemory = 0;
    mExternalTimePercentage = 0;
    mCurrentInitiator = eTransitionInitiator_Invalid;
    mRequestingDelete = false;
    mRequestDeleteFrame = 0;
    mScreenGrabHandle.mTextureId = tScreenGrabHandle::kNoScreenGrab;
    cTransitionObj::InitializeBuffers();
    InitScriptObject();
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", _$_14cTransitionMan);
#ifdef SKIP_ASM
cTransitionMan::~cTransitionMan()
{
    EndTransition();
    if (mRequestingDelete) {
        cGraphicsMan_TheGraphicsMan->RemoveScreenGrabTexture(mScreenGrabHandle);
        mRequestingDelete = false;
    }
    DeInitScriptObject();
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", StartTransition__14cTransitionMan20eTransitionInitiatorP14cTransitionObjT2fffbPf);
#ifdef SKIP_ASM
// Puts one picture over the screen, holds it and takes another away: either may be 0. A screen grab is taken when the
// second begins, which then draws it (a cross-fade). The time comes from @p externalTimePercentage if there is one. The
// objects are the manager's from here.
bool cTransitionMan::StartTransition(eTransitionInitiator initiator, cTransitionObj* transitionIn,
                                     cTransitionObj* transitionOut, float inTime, float holdTime, float outTime,
                                     bool useScreenGrab, float* externalTimePercentage)
{
    if (mbPlayingTransition) {
        EndTransition();
    }
    mCurrentInitiator = initiator;
    mExternalTimePercentage = externalTimePercentage;
    if (useScreenGrab) {
        if (mRequestingDelete) {
            mRequestingDelete = false;
        }
        if (!mScreenGrabHandle.isHeld()) {
            cGraphicsMan_TheGraphicsMan->CreateScreenGrabTexture(mScreenGrabHandle, 256, 256);
            if (!mScreenGrabHandle.isHeld()) {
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
    mbPlayingTransition = true;
    mfCurrentTime = 0.0f;
    mUsingScreenGrab = useScreenGrab;
    if (useScreenGrab) {
        mRequestingScreenGrab = true;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", StartTransitionIn__14cTransitionMan20eTransitionInitiatorP14cTransitionObjff);
#ifdef SKIP_ASM
/**
 * Starts a transition with only an in-object: cTransitionMan::StartTransition with no out-object, no out time and no
 * screen grab.
 *
 * Nothing in the retail code references it.
 *
 * @param initiator  the initiator
 * @param transitionIn  the transition object to play in
 * @param inTime  the in time
 * @param holdTime  the hold time
 */
void cTransitionMan::StartTransitionIn(eTransitionInitiator initiator, cTransitionObj* transitionIn, float inTime,
                                       float holdTime)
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
 * When no transition is active it calls cTransitionMan::StartTransition with only an out object and @p outTime as the
 * out time. Otherwise it stores @p transition as the out object (+0x50) and @p outTime as the out time (+0x5C) and
 * returns 1.
 *
 * @param initiator  who started it (On Tour initiator)
 * @param transition  transition object for the out part (On Tour transition)
 * @param outTime  length of the out part (On Tour outTime)
 * @return cTransitionMan::StartTransition's result, or 1 when added to a running transition
 */
int cTransitionMan::StartTransitionOut(eTransitionInitiator initiator, cTransitionObj* transition, float outTime)
{
    if (!mbPlayingTransition) {
        return StartTransition(initiator, 0, transition, 0.0f, 0.0f, outTime, false, 0);
    }
    mTransitionOut = transition;
    mfOutTime = outTime;
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionman", StartTransitionScreenGrab__14cTransitionMan20eTransitionInitiatorP14cTransitionObjfPf);
#ifdef SKIP_ASM
/**
 * Starts a transition that plays out over a grab of the current screen.
 *
 * Calls cTransitionMan::StartTransition with no in object, @p transition as the out object, zero in and hold times, @p
 * transitionTime as the out time, the screen grab on and @p externalTimePercentage as the external time pointer.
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
void cTransitionMan::EndTransition()
{
    if (mbPlayingTransition) {
        mbPlayingTransition = false;
        mNumPause = 0;
        delete mTransitionIn;
        mTransitionIn = 0;
        delete mTransitionOut;
        mTransitionOut = 0;
        mExternalTimePercentage = 0;
        if (mScreenGrabHandle.isHeld()) {
            mRequestingDelete = true;   // the frames being drawn still have it
            mRequestDeleteFrame = cGraphicsMan_TheGraphicsMan->getCurrentFrameCount();
            mRequestingScreenGrab = false;
            mUsingScreenGrab = false;
        }
        mCurrentInitiator = eTransitionInitiator_Invalid;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", PauseTransition__14cTransitionManb);
#ifdef SKIP_ASM
// Pauses add up: as many have to end.
void cTransitionMan::PauseTransition(bool pause)
{
    if (!mbPlayingTransition) {
        mNumPause = 0;
        return;
    }
    if (pause) {
        mNumPause++;
        return;
    }
    if (mNumPause != 0) {
        mNumPause--;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", GetTransitionTimeLeft__14cTransitionMan);
#ifdef SKIP_ASM
float cTransitionMan::GetTransitionTimeLeft()
{
    if (!mbPlayingTransition) {
        return 0.0f;
    }
    float timeLeft = mfInTime + mfHoldTime + mfOutTime - mfCurrentTime;
    if (timeLeft < 0.0f) {
        return 0.0f;
    }
    return timeLeft;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", update__14cTransitionMan);
#ifdef SKIP_ASM
void cTransitionMan::update()
{
    cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
    if (mRequestingDelete) {
        if (GrMan->getCurrentFrameCount() - mRequestDeleteFrame >= 3) {
            GrMan->RemoveScreenGrabTexture(mScreenGrabHandle);
            mRequestingDelete = false;
        }
    }
    if (!mbPlayingTransition) return;
    if (mNumPause != 0) return;
    if (mInUse > 0) {
        mfCurrentTime = mInfo.currTime;     // a script has it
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
void cTransitionMan::render()
{
    if (mViewIndex != (int)SSXApp->Game->ViewMan->m_uiCurrentView) {
        return;
    }
    FigureOutTransitionUVs();
    cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
    if (!mbPlayingTransition) {
        return;
    }
    float time = mfCurrentTime;
    if (mRequestingScreenGrab && mfInTime + mfHoldTime <= time) {
        GrMan->TakeScreenGrab(mScreenGrabHandle);
        mRequestingScreenGrab = false;
    }
    cTransitionObj* transition;
    float amount;
    if (mTransitionIn == 0) {
        amount = 1.0f - (time - mfHoldTime) / mfOutTime;
        transition = mTransitionOut;
    } else if (time < mfInTime || mTransitionOut == 0) {
        amount = time / mfInTime;
        transition = mTransitionIn;
    } else if (time < mfInTime + mfHoldTime) {
        amount = 1.0f;
        transition = mTransitionIn;
    } else {
        amount = 1.0f - (time - (mfInTime + mfHoldTime)) / mfOutTime;
        transition = mTransitionOut;
    }
    amount = bracket(0.0f, amount, 1.0f);
    if (amount >= 0.93f) {
        cWorldPainterMan::reset();      // nobody sees the light jump behind it
    }
    PC_HOOK(transition_alpha, this, &amount); // PC: the online pre-race's start shown (pc/net/prerace.cpp)
    GrMan->PushDrawState();
    GrMan->PushViewport();
    GrMan->PushView();
    GrMan->IdentityView();
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_SCREENFX);
    GrMan->SetDepthMask(1);
    GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 20);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    GrMan->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 0);
    GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    if (mUsingScreenGrab) {
        GrMan->SetTexture(mScreenGrabHandle.mTextureId, 0);
    } else {
        GrMan->SetTexture(sTextureState::kNoTexture, 0);
    }
    if (!mUsingScreenGrab || !mRequestingScreenGrab) {
        transition->Draw(amount);
    }
    GrMan->PopView();
    GrMan->PopViewport();
    GrMan->PopDrawState();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionman", OnStartObjectUse__14cTransitionMani);
#ifdef SKIP_ASM
void cTransitionMan::OnStartObjectUse(int playerID)
{
    const tScriptObjTransitionInfo& info = mInfo;
    cScriptObjTransition::OnStartObjectUse(playerID);
    if (info.transition != keScriptTransition_CrossFade) {
        cTransitionObj* transitionIn = ScriptEngine->MakeTransitionObject(info.transition, info.transitionColour);
        cTransitionObj* transitionOut = ScriptEngine->MakeTransitionObject(info.transition, info.transitionColour);
        StartTransition(eTransitionInitiator_NIS, transitionIn, transitionOut, info.outTime, info.holdTime,
                        info.inTime, false, 0);
    } else {
        cTransitionObj* transition = ScriptEngine->MakeTransitionObject(keScriptTransition_CrossFade,
                                                                        info.transitionColour);
        StartTransitionScreenGrab(eTransitionInitiator_NIS, transition, info.outTime, 0);
    }
    mfCurrentTime = info.currTime;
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
int cTransitionMan::IsTransitionPending()
{
    return mUsingScreenGrab && mRequestingScreenGrab;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", InitializeBuffers__14cTransitionObj);
#ifdef SKIP_ASM
void cTransitionObj::InitializeBuffers()
{
    for (int i = 0; i < kNumBuffers; i++) {
        mbBufferUsed[i] = false;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", __nw__14cTransitionObjUi);
#ifdef SKIP_ASM
void* cTransitionObj::operator new(unsigned int size)
{
    for (int i = 0; i < kNumBuffers; i++) {
        if (!mbBufferUsed[i]) {
            mbBufferUsed[i] = true;
            return mBuffer[i];
        }
    }
    return no_warnings;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionman", __dl__14cTransitionObjPv);
#ifdef SKIP_ASM
void cTransitionObj::operator delete(void* memory)
{
    if (memory == 0) {
        return;
    }
    for (int i = 0; i < kNumBuffers; i++) {
        if (mBuffer[i] == memory) {
            mbBufferUsed[i] = false;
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
