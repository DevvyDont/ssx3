#include "vtable.h"
#include "common.h"
#include "scripter/scriptdatabaseobject.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/scriptobj.h"
#include "scripter/bxscriptengine.h"
#if !RETAIL_VTABLES
#include "scripter/scriptobjcammgr.h"     // the camera manager's class (Pause / ResumeObjScript's host calls)
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", __20cScriptObjTransition);
#ifdef SKIP_ASM
/**
 * Constructs a script transition object with no transition running.
 *
 * Runs the cScriptObject constructor with object type 2 (transition) (g++ then installs cScriptObjTransition_vtbl),
 * clears the camera manager, sets the player ID to -1 and the transition to Num (none), and zeroes the in, hold and
 * out times, the colour and the clock.
 */
cScriptObjTransition::cScriptObjTransition() : cScriptObject(keScriptObjectType_Transition), mpCameraManager(0)
{
    mInfo.currTime = 0.0f;
    mPlayerID = -1;
    mInfo.transition = keScriptTransition_Num;
    mInfo.inTime = 0.0f;
    mInfo.holdTime = 0.0f;
    mInfo.outTime = 0.0f;
    mInfo.transitionColour = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", Update__20cScriptObjTransitionf);
#ifdef SKIP_ASM
/**
 * Advances a running transition and ends it once its time is up.
 *
 * While a player owns the transition (mPlayerID >= 0), adds @p frameDelta / 60 to the clock (mInfo.currTime); once
 * the clock reaches the sum of the in, hold and out times less 0.01, calls SetTransition with transition Num (none).
 *
 * @param frameDelta  the frame delta in frames
 */
void cScriptObjTransition::Update(float frameDelta)
{
    int playerID = mPlayerID;
    if (playerID >= 0) {
        float currTime = mInfo.currTime + frameDelta * (1.0f / 60.0f);
        mInfo.currTime = currTime;
        if (mInfo.inTime + mInfo.holdTime + mInfo.outTime - 0.01f <= currTime) {
            SetTransition(playerID, keScriptTransition_Num, 0.0f, 0.0f, 0.0f, 0.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", SetCameraManager__20cScriptObjTransitionP23cScriptObjCameraManager);
#ifdef SKIP_ASM
/**
 * Sets a script transition object's camera manager (mpCameraManager).
 *
 * @param pManager  the camera manager
 */
void cScriptObjTransition::SetCameraManager(cScriptObjCameraManager* pManager)
{
    mpCameraManager = pManager;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", SetTransition__20cScriptObjTransitioni17eScriptTransitionffff);
#ifdef SKIP_ASM
/**
 * Starts or ends a transition, keeping the current colour: the full SetTransition with mInfo.transitionColour.
 *
 * @param playerID  the player that owns the transition
 * @param transition  the transition kind (Num = none)
 * @param currFrame  the current frame within the transition
 * @param outFrames  the fade-out length in frames
 * @param inFrames  the fade-in length in frames
 * @param holdFrames  the hold length in frames
 */
void cScriptObjTransition::SetTransition(int playerID, eScriptTransition transition, float currFrame, float outFrames,
                                         float inFrames, float holdFrames)
{
    SetTransition(playerID, transition, mInfo.transitionColour, currFrame, outFrames, inFrames, holdFrames);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", SetTransition__20cScriptObjTransitioni17eScriptTransitioniffff);
#ifdef SKIP_ASM
/**
 * Ends the running transition and starts a new one, or just ends it.
 *
 * When a transition is running (not Num) the object's virtual at slot 5 (cScriptObject::OnEndObjectUse in
 * cScriptObjTransition_vtbl) is called with the owning player. When @p transition is Num, or the in, hold and out
 * frames together do not exceed @p currFrame, everything is cleared: transition Num, player -1, times and clock 0.
 * Otherwise the new transition, colour and player are stored, the clock restarts at 0, the in, hold and out frames are
 * stored as seconds (/ 60), and the virtual at slot 4 (cScriptObject::OnStartObjectUse) is called with the player.
 *
 * @param playerID  the player that owns the transition
 * @param transition  the transition kind (Num = none)
 * @param transitionColour  the transition colour
 * @param currFrame  the current frame within the transition; only decides whether it is already over
 * @param outFrames  the fade-out length in frames
 * @param inFrames  the fade-in length in frames
 * @param holdFrames  the hold length in frames
 */
void cScriptObjTransition::SetTransition(int playerID, eScriptTransition transition, int transitionColour,
                                         float currFrame, float outFrames, float inFrames, float holdFrames)
{
    if (mInfo.transition != keScriptTransition_Num) {
        OnEndObjectUse(mPlayerID);
    }
    if (transition == keScriptTransition_Num || inFrames + holdFrames + outFrames <= currFrame) {
        mInfo.transition = keScriptTransition_Num;
        mInfo.inTime = 0.0f;
        mInfo.holdTime = 0.0f;
        mPlayerID = -1;
        mInfo.outTime = 0.0f;
        mInfo.currTime = 0.0f;
    } else {
        mInfo.transition = transition;
        mInfo.transitionColour = transitionColour;
        mInfo.currTime = 0.0f;
        mPlayerID = playerID;
        mInfo.inTime = inFrames * (1.0f / 60.0f);
        mInfo.holdTime = holdFrames * (1.0f / 60.0f);
        mInfo.outTime = outFrames * (1.0f / 60.0f);
        OnStartObjectUse(mPlayerID);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", IsInUseByPlayer__20cScriptObjTransitioni);
#ifdef SKIP_ASM
/**
 * Returns whether the transition is owned by player @p playerID (mPlayerID).
 *
 * cSSXScriptEngine::IsObjInUseByPlayer calls it.
 *
 * @param playerID  the player ID
 * @return true when owned by that player
 */
bool cScriptObjTransition::IsInUseByPlayer(int playerID)
{
    return mPlayerID == playerID;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", PauseObjScript__20cScriptObjTransition);
#ifdef SKIP_ASM
class cBxScriptVirt {
public:
    int field_0x0;
    int field_0x4;
    int field_0x8;
    virtual void v01();
    virtual void PauseObjScript();
    virtual void ResumeObjScript();
};

/**
 * Pauses the transition object's script: calls the second virtual of the object at +0x10 (On Tour mpCameraManager,
 * a cScriptEntity; presumably PauseEntityScript).
 */
void cScriptObjTransition::PauseObjScript()
{
#if RETAIL_VTABLES
    ((cBxScriptVirt*)mpCameraManager)->PauseObjScript();
#else
    mpCameraManager->PauseObjScript();
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjtransition", ResumeObjScript__20cScriptObjTransition);
#ifdef SKIP_ASM
/**
 * Resumes the transition object's script: calls the third virtual of the object at +0x10 (On Tour mpCameraManager,
 * a cScriptEntity; presumably ResumeEntityScript).
 */
void cScriptObjTransition::ResumeObjScript()
{
#if RETAIL_VTABLES
    ((cBxScriptVirt*)mpCameraManager)->ResumeObjScript();
#else
    mpCameraManager->ResumeObjScript();
#endif /* RETAIL_VTABLES */
}
#endif
