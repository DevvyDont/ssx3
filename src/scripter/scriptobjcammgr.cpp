#include "vtable.h"
#include "common.h"
#include "scripter/scriptentity.h"
#include "scripter/scriptobjtransition.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/script/scriptcontroller.h"
#include "ui/uithing.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "bx/math3d.h"
#include "main/gameviewman.h"
#include "scripter/scriptentitycam.h"
#include "ui/uiengine.h"
#include "scripter/scriptobjrider.h"
#include "scripter/scriptobjcammgr.h"
#include "ai/player.h"
#include "inseq/scriptplayerentity.h"
#include "scripter/bxscriptengine.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/scriptobj.h"
#include "scripter/scriptdatabaseobject.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "ai/focusbox.h"
#include "be/belibrary.h"
#include "camera/race/racecontroller.h"
#include "wscript/wscriptman.h"
#include "bx/memory.h"
#include "scripter/scriptdbobject.h"
#include "sound/audiointerface.h"

#ifdef SKIP_ASM
extern "C" void Update__23cScriptObjCameraManager(cScriptObjCameraManager* slot);
extern "C" int AddCameraObject__23cScriptObjCameraManagerP16cScriptObjCamera(cScriptObjCameraManager* self, cScriptObjCamera* obj);
extern "C" int cScriptObjCameraManager_SetTransitionObject(cScriptObjCameraManager* self, void* obj);
extern "C" void RemoveCameraObject__23cScriptObjCameraManagerP16cScriptObjCamera(void* slot, void* obj);
tSSXHeaderCameraManager* GetSSXCameraManagerHeader(void* pPlayer);
extern "C" void GetSSXCameraManagerFrame(void* pPlayer, tSSXFrameCameraManager* frame);
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", __23cScriptObjCameraManager);
#ifdef SKIP_ASM
#include "object/being.h"
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "scripter/ssxscriptengine_classes.h"

/**
 * Constructs a script camera manager: a cScriptObject of type 0 plus a script entity with nine entity slots.
 *
 * Builds the cScriptObject base (type 0) and the cScriptEntity base (+0x10), constructs nine 0x14-byte slots at +0x1C
 * (cScriptEntityCamera::cScriptEntityCamera) and points each one's owner word (+0x10) at the manager, clears the two
 * camera object pointers (+0xD0) and the transition object (+0xD8), sets the view index (+0xF8) to -1 and resets the
 * script state with cScriptObjCameraManager::ResetScriptManagementVars (On Tour ResetScriptManagementVars). The C++
 * view class here is named cScriptEngine_1018.
 */
cScriptEngine_1018::cScriptEngine_1018() : cScriptObject_1018(0)
{
    for (int i = 1; i >= 0; i--) {
        mpCameraObjects[i] = 0;
    }
    for (int i = 0; i < 9; i++) {
        slots[i].setOwner(this);
    }
    mpTransitionObject = 0;
    mViewIndex = -1;
    ResetScriptManagementVars__23cScriptObjCameraManager(this);
}

// PORT: the retail names of the vtables g++ references here.
__asm__("_vt$18cScriptEngine_1018$18cScriptEntity_1018 = cScriptObjCameraManager_cScriptEntity_vtbl\n"
        "_vt$18cScriptEngine_1018 = cScriptObjCameraManager_vtbl\n");
#else
/**
 * Constructs a script camera manager: a cScriptObject of type keScriptObjectType_CameraManager plus a script entity
 * with nine entity cameras (mEntityCameras).
 *
 * Points each entity camera's mpCamManager at the manager, clears the two camera objects (mpCameraObjects) and the
 * transition object (mpTransitionObject), sets mViewIndex to -1 and resets the script state with
 * ResetScriptManagementVars(). The PS2 build compiles this constructor from the view above (cScriptEngine_1018).
 */
cScriptObjCameraManager::cScriptObjCameraManager() : cScriptObject(keScriptObjectType_CameraManager)
{
    mpCameraObjects[0] = 0;
    mpCameraObjects[1] = 0;
    for (int i = 0; i < 9; i++) {
        mEntityCameras[i].mpCamManager = this;
    }
    mpTransitionObject = 0;
    mViewIndex = -1;
    ResetScriptManagementVars();
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", Update__23cScriptObjCameraManager);
#ifdef SKIP_ASM
extern "C" void SetupCameraObject__23cScriptObjCameraManagerii(cScriptObjCameraManager* self, int a1, int a2);


/**
 * Per-frame update of a script camera manager in use: follows its view's camera and sets its cameras up once.
 *
 * Only while in use (mInUse > 0): copies the position (Pose.P) of the camera of view mViewIndex
 * (SSXApp->Game->ViewMan->PlayerCamera) into the focus box position (mFocusBox) and, while mpEntity is still 0, calls
 * cScriptObjCameraManager::SetupCameraObject(self, 0, 0) (On Tour SetupCameraObject). cSSXScriptEngine::Update runs it
 * on both managers every frame.
 */
void cScriptObjCameraManager::Update()
{
    if (mInUse > 0) {
        cCamera* camera = SSXApp->Game->ViewMan->PlayerCamera[mViewIndex];
        mFocusBox = camera->Pose.P;
        if (mpEntity == 0) {
            SetupCameraObject(0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", SetViewIndex__23cScriptObjCameraManageri);
#ifdef SKIP_ASM
/**
 * Sets a script camera manager's view index (+0xF8).
 *
 * @param val  the view index
 */
void cScriptObjCameraManager::SetViewIndex(int val)
{
    mViewIndex = val;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", GetNumScriptEntities__23cScriptObjCameraManager);
#ifdef SKIP_ASM
/**
 * Returns the number of script entities of a script camera manager: 10 (itself and its 9 entity cameras).
 *
 * @return 10
 */
int cScriptObjCameraManager::GetNumScriptEntities()
{
    return 10;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", GetScriptEntity__23cScriptObjCameraManageri);
#ifdef SKIP_ASM
/**
 * Returns script entity @p index of a script camera manager: 0 is itself (its cScriptEntity base), 1-9 its entity
 * cameras (mEntityCameras). The index is not range-checked.
 *
 * @param index  the entity index (0-9)
 * @return the entity
 */
cScriptEntity* cScriptObjCameraManager::GetScriptEntity(int index)
{
    if (index == 0) {
        return this;
    }
    return &mEntityCameras[index - 1];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobjcammgr", AddCameraObject__23cScriptObjCameraManagerP16cScriptObjCamera);
#ifdef SKIP_ASM
/**
 * Attaches a script camera object to the camera manager: stores it in the first free of the 2 camera slots (+0xD0) and
 * sets its camera manager (cScriptObjCamera::SetCameraManager).
 *
 * @param obj  the script camera object
 * @return true, or false when both slots are taken
 */
bool cScriptObjCameraManager::AddCameraObject(cScriptObjCamera* obj)
{
    void** slots = (void**)&mpCameraObjects;
    for (int i = 0; i < 2; i++) {
        if (slots[i] == 0) {
            slots[i] = ((void*)obj);
            obj->SetCameraManager(this);
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", RemoveCameraObject__23cScriptObjCameraManagerP16cScriptObjCamera);
#ifdef SKIP_ASM
// PORT: the unit declares cScriptObjCameraManager::RemoveCameraObject(void*, void*) returning void; it returns
// found/not found.
/**
 * Detaches a script camera object from the camera manager.
 *
 * Finds the camera slot (mpCameraObjects) holding an object with the same object ID (mObjID) as @p key. If the
 * manager is in use (mInUse) and that camera has an entity bound (mpCameraEntity), unbinds it
 * (cScriptObjCamera::SetCameraEntity with 0) and frees the attachment (mAttachedCameraObject) that pointed at the slot.
 * Then clears the camera's manager (cScriptObjCamera::SetCameraManager with 0) and the slot.
 *
 * @param key  the script camera object
 * @return true, or false when it was not attached
 */
bool cScriptObjCameraManager::RemoveCameraObject(cScriptObjCamera* key)
{
    int k = key->mObjID;
    for (int i = 0; i < 2; i++) {
        cScriptObjCamera* cameraObj = mpCameraObjects[i];
        if (cameraObj != 0 && cameraObj->mObjID == k) {
            if (mInUse > 0 && cameraObj->mpCameraEntity != 0) {
                cameraObj->SetCameraEntity(0);
                for (int j = 0; j < 2; j++) {
                    if (mAttachedCameraObject[j] == i) {
                        mAttachedCameraObject[j] = -1;
                        break;
                    }
                }
            }
            mpCameraObjects[i]->SetCameraManager(0);
            mpCameraObjects[i] = 0;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", cScriptObjCameraManager_SetTransitionObject);
#ifdef SKIP_ASM
/**
 * Sets or clears the camera manager's transition object (mpTransitionObject).
 *
 * @p obj 0 clears it: a transition in use (mInUse) is stopped (SetTransition with player -1 and transition Num, none)
 * and mInTransition cleared, then the object's camera manager is cleared (SetCameraManager) and the slot emptied.
 * Otherwise @p obj is stored, when no object is set yet, and given this manager.
 *
 * Likely bug: clearing when no transition object is set dereferences a null pointer.
 *
 * @param obj  the script transition object, or 0 to clear
 * @return true, or false when another transition object is already set
 */
bool cScriptObjCameraManager::SetTransitionObject(void* obj)
{
    if (obj == 0) {
        cScriptObjTransition* cur = mpTransitionObject;
        if (cur->mInUse > 0) {
            cur->SetTransition(-1, keScriptTransition_Num, 0.0f, 0.0f, 0.0f, 0.0f);
            mInTransition = 0;
        }
        mpTransitionObject->SetCameraManager(0);
        mpTransitionObject = 0;
        return true;
    }
    if (mpTransitionObject != 0) {
        return false;
    }
    mpTransitionObject = (cScriptObjTransition*)obj;
    mpTransitionObject->SetCameraManager(this);
    return true;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", OnStartObjectUse__23cScriptObjCameraManageri);
#ifdef SKIP_ASM
extern "C" void ResetScriptManagementVars__23cScriptObjCameraManager(void* self);
// PORT: these two are declared (void*) but called with a second argument.

/**
 * Takes a script camera manager into use for a player: reserves it, resets its state and adds its focus box when that
 * player is playing the NIS.
 *
 * Marks the object reserved for the player in the script database (cScriptDatabaseObject::MarkObjectAsReserved on
 * cScriptDatabaseObject::GetDatabaseObject(), On Tour MarkObjectAsReserved) and resets the management state
 * (cScriptObjCameraManager::ResetScriptManagementVars). When cSSXScriptEngine::IsPlayingNISListPlayer accepts the
 * player's script player (cBXScriptEngine::GetRequestPlayerByPlayerID) it adds the focus box (+0x100) to the AI's
 * focus manager (cFocusMan::addbox, On Tour cFocusMan::addbox, on AI +0xA4) and sets the focus-box flag (+0x110). Ends
 * with the base cScriptObject::OnStartObjectUse (one more use).
 *
 * @param val  the player ID
 */
void cScriptObjCameraManager::OnStartObjectUse(int val)
{
    cScriptDatabaseObject::GetDatabaseObject()->MarkObjectAsReserved(mObjID, val);
    ResetScriptManagementVars();
    if (ScriptEngine->IsPlayingNISListPlayer(ScriptEngine->GetRequestPlayerByPlayerID(val)) != 0) {
        SSXApp->Game->AI->FocusMan->addbox((cFocusBox*)&mFocusBox);
        mUseFocusBox = 1;
    }
    cScriptObject::OnStartObjectUse(val);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", OnEndObjectUse__23cScriptObjCameraManageri);
#ifdef SKIP_ASM
extern "C" void removebox__9cFocusManP9cFocusBox(void* a, void* b, void* c);

/**
 * Releases a script camera manager: unreserves it, detaches its cameras and transition and removes its focus box.
 *
 * Unreserves the object in the script database (cScriptDatabaseObject::MarkObjectAsUnreserved on
 * cScriptDatabaseObject::GetDatabaseObject(), On Tour MarkObjectAsUnreserved), clears the camera entity
 * (cScriptObjCamera::SetCameraEntity, On Tour cScriptObjCamera::SetCameraEntity) of each attached camera (indices in
 * mAttachedCameraObject into mpCameraObjects) and sets its index to -1, resets the transition object
 * (mpTransitionObject) with SetTransition(-1, Num, 0.0, 0.0, 0.0, 0.0), removes the focus box (mFocusBox) from the AI's focus manager when it was added
 * (mUseFocusBox; cFocusMan::removebox, On Tour cFocusMan::removebox), resets the state
 * (cScriptObjCameraManager::ResetScriptManagementVars) and drops one use (the base cScriptObject::OnEndObjectUse).
 *
 * @param playerID  the player ID
 */
void cScriptObjCameraManager::OnEndObjectUse(int playerID)
{
    cScriptDatabaseObject::GetDatabaseObject()->MarkObjectAsUnreserved(mObjID);
    for (int i = 0; i < 2; i++) {
        int cameraIndex = mAttachedCameraObject[i];
        if (cameraIndex >= 0) {
            mpCameraObjects[cameraIndex]->SetCameraEntity(0);
            mAttachedCameraObject[i] = -1;
        }
    }
    if (mpTransitionObject != 0) {
        mpTransitionObject->SetTransition(-1, keScriptTransition_Num, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    if (mUseFocusBox != 0) {
        cAI* lvl = SSXApp->Game->AI;
        removebox__9cFocusManP9cFocusBox(lvl->FocusMan, &mFocusBox, lvl);
        mUseFocusBox = 0;
    }
    ResetScriptManagementVars();
    cScriptObject::OnEndObjectUse(playerID);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", OnInSeqKeyEvent__23cScriptObjCameraManagerP19cScriptPlayerEntityifi);
#ifdef SKIP_ASM
extern "C" void DoCameraTransition__23cScriptObjCameraManagerP22tSSXFrameCameraManagerf(cScriptObjCameraManager* self, tSSXFrameCameraManager* frame,
                                                          float t);

/**
 * Handles an in-sequence key event for the camera manager: starts camera transitions and releases unused tracks.
 *
 * Does nothing unless @p flags has bit 4 or 8. Reads the manager frame (GetSSXCameraManagerFrame: active camera count,
 * list). - Bit 4: starts the transition to the first active camera (cScriptObjCameraManager::DoCameraTransition),
 * except that with music sync on (the header's musicSync, GetSSXCameraManagerHeader), 2 or more active cameras, no beat
 * yet (mBeatOccurred) and that camera's transition-in 8, it only marks a cut as pending on the beat (mCutOnBeat). - Bit
 * 8: with no active cameras, stops the transition object (mpTransitionObject;
 * SetTransition, transition Num) and releases both tracks (cScriptObjCameraManager::SetupCameraObject
 * with 9). Otherwise runs a pending cut and clears it, then releases each track no active camera uses.
 *
 * @param obj  the InSeq player entity
 * @param type  the entity type (unused)
 * @param currFrame  the current frame
 * @param flags  the event bits
 */
void cScriptObjCameraManager::OnInSeqKeyEvent(cScriptPlayerEntity* obj, int type, float currFrame, int flags)
{
    if ((flags & 0xC) == 0)
        return;
    tSSXFrameCameraManager frame;
    GetSSXCameraManagerFrame(obj, &frame);
    if (flags & 4)
    {
        int go = 1;
        if (GetSSXCameraManagerHeader(obj)->musicSync != 0)
        {
            tActiveCamera* head = frame.pActiveCameraList;
            if (frame.numActiveCamera >= 2 && mBeatOccurred == 0
                && head->pCustom->transitionIn == keScriptTransition_Cut)
            {
                mCutOnBeat = go;
                go = 0;
            }
        }
        if (go)
            DoCameraTransition(&frame, currFrame);
    }
    if (flags & 8)
    {
        if (frame.numActiveCamera == 0)
        {
            cScriptObjTransition* fade = mpTransitionObject;
            if (fade)
                fade->SetTransition(-1, keScriptTransition_Num, 0.0f, 0.0f, 0.0f, 0.0f);
            for (int i = 0; i < 2; i++)
                SetupCameraObject(i, 9);
            return;
        }
        if (mCutOnBeat)
        {
            DoCameraTransition(&frame, currFrame);
            mCutOnBeat = 0;
        }
        int mask = 0;
        for (tActiveCamera* n = frame.pActiveCameraList; n; n = n->pNext)
            mask |= 1 << n->data.track;
        for (int i = 0; i < 2; i++)
        {
            if (((mask >> i) & 1) == 0)
                SetupCameraObject(i, 9);
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", OnInSeqUpdate__23cScriptObjCameraManagerP19cScriptPlayerEntityiffi);
#ifdef SKIP_ASM
extern "C" int GetCameraObjectByTrack__23cScriptObjCameraManageri(cScriptObjCameraManager* self, int i);

/**
 * Updates the camera manager for this frame: tracks the music beat and advances the running camera transition.
 *
 * With music sync on (the header's musicSync, GetSSXCameraManagerHeader): clears the beat flag (mBeatOccurred); when
 * the audio's song plays (MusicSys.mSongPlaying) the beat time left (cMusicSys::GetTimeToNextBeat) rising above the last value
 * (mLastBeatTimeLeft) is a beat: the flag is set and a pending cut (mCutOnBeat) runs now
 * (cScriptObjCameraManager::DoCameraTransition). The value is stored in mLastBeatTimeLeft. Without a song the beat flag
 * is just set.
 *
 * Then, with active cameras and a transition running (mInTransition), by the first camera's transition-in
 * (eScriptTransition): - keScriptTransition_CameraBlend:
 * its track's camera gets weight (frame - start) / overlap frames and the other track's camera the rest; the transition
 * ends after start + overlap, or at once when the other track has no camera. - Fade .. WipeCircle: advances the
 * transition object
 * (cScriptObjTransition::Update) by @p dt, ending when it is no longer in use (mInUse); until then, and before start +
 * overlap, the other camera keeps weight 1 and this one 0; after, this one gets 1. - CrossFade: advances the transition
 * object as above. Cut: nothing.
 *
 * @param obj  the InSeq player entity
 * @param type  the entity type (unused)
 * @param currFrame  the current frame
 * @param dt  the frame delta
 * @param eventBits  the event bits (unused)
 */
void cScriptObjCameraManager::OnInSeqUpdate(cScriptPlayerEntity* obj, int type, float currFrame, float dt,
                                            int eventBits)
{
    tSSXFrameCameraManager frame;
    GetSSXCameraManagerFrame(obj, &frame);
    if (GetSSXCameraManagerHeader(obj)->musicSync != 0) {
        mBeatOccurred = 0;
        cSSXAudio* soundMan = cAudioInterface::bxAudio();
        cMusicSys& timer = *soundMan;
        if (soundMan->mSongPlaying != 0) {
            float now = timer.GetTimeToNextBeat();
            if (mLastBeatTimeLeft < now) {
                mBeatOccurred = 1;
                if (mCutOnBeat != 0) {
                    DoCameraTransition(&frame, currFrame);
                    mCutOnBeat = 0;
                }
            }
            mLastBeatTimeLeft = now;
        } else {
            mBeatOccurred = 1;
        }
    }
    if (frame.numActiveCamera == 0) {
        return;
    }
    if (mInTransition == 0) {
        return;
    }
    tActiveCamera* n = frame.pActiveCameraList;
    switch (n->pCustom->transitionIn) {
    case keScriptTransition_CameraBlend: {
        if ((float)(n->data.overlapInFrames + n->data.scriptStartFrame) < currFrame) {
            mInTransition = 0;
        }
        cScriptObjCamera* camera = GetCameraObjectByTrack(n->data.track);
        cScriptObjCamera* otherCamera = GetCameraObjectByTrack(1 - n->data.track);
        if (otherCamera == 0) {
            mInTransition = 0;
            break;
        }
        float w = 1.0f;
        if ((float)(n->data.overlapInFrames + n->data.scriptStartFrame) < currFrame) {
            mInTransition = 0;
        } else {
            w = (currFrame - (float)n->data.scriptStartFrame) / (float)n->data.overlapInFrames;
        }
        camera->SetCameraWeight(w);
        otherCamera->SetCameraWeight(1.0f - w);
        break;
    }
    case keScriptTransition_Fade:
    case keScriptTransition_WipeLeft:
    case keScriptTransition_WipeRight:
    case keScriptTransition_WipeUp:
    case keScriptTransition_WipeDown:
    case keScriptTransition_WipeCircle: {
        cScriptObjCamera* camera = GetCameraObjectByTrack(n->data.track);
        cScriptObjCamera* otherCamera = GetCameraObjectByTrack(1 - n->data.track);
        mpTransitionObject->Update(dt);
        if (mpTransitionObject->mInUse <= 0) {
            mInTransition = 0;
        }
        if (mInTransition != 0 && otherCamera != 0 &&
            currFrame < (float)(n->data.overlapInFrames + n->data.scriptStartFrame)) {
            otherCamera->SetCameraWeight(1.0f);
            camera->SetCameraWeight(0.0f);
        } else {
            if (otherCamera != 0) {
                otherCamera->SetCameraWeight(0.0f);
            }
            camera->SetCameraWeight(1.0f);
        }
        break;
    }
    case keScriptTransition_CrossFade:
        mpTransitionObject->Update(dt);
        if (mpTransitionObject->mInUse <= 0) {
            mInTransition = 0;
        }
        break;
    case keScriptTransition_Cut:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", IsMatchingEntity__23cScriptObjCameraManagerP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Returns whether the camera manager takes an InSeq entity: entity type 4 whose script setup info
 * (cSSXScriptEngine::GetScriptSetupInfo for the entity's player, mpOwner) has this manager's view index (mViewIndex) as
 * its viewIndex.
 *
 * @param entity  the InSeq player entity
 * @param n  the entity type
 * @return whether it matches
 */
bool cScriptObjCameraManager::IsMatchingEntity(cScriptPlayerEntity* entity, int n)
{
    if (n != keSSXEntityType_CameraManager) {
        return false;
    }
    tSSXScriptSetupInfo* setupInfo = ScriptEngine->GetScriptSetupInfo(entity->mpOwner);
    return setupInfo->viewIndex == mViewIndex;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", ResetScriptManagementVars__23cScriptObjCameraManager);
#ifdef SKIP_ASM
/**
 * Resets a script camera manager's per-script state: no attached cameras, no transition or beat, no focus box.
 *
 * Sets both attached camera indices (mAttachedCameraObject) to -1, the beat flag (mBeatOccurred) to 1, the last beat
 * time (mLastBeatTimeLeft) to 1e9 and the focus box position (mFocusBox) to (0, 0, 0, 1), and clears the main camera
 * index (mMainCameraIndex), the in-transition flag (mInTransition), the cut-on-beat flag (mCutOnBeat) and the
 * focus-box flag (mUseFocusBox). On Tour's bools are bytes; here they are words, so the fields after mMainCameraIndex
 * sit 8 bytes later than in On Tour.
 */
void cScriptObjCameraManager::ResetScriptManagementVars()
{
    int i;
    int noCamera = -1;
    int* ids = mAttachedCameraObject;
    for (i = 1; i >= 0; i--) {
        ids[i] = noCamera;
    }
    mBeatOccurred = 1;
    mLastBeatTimeLeft = 1000000000.0f;
    mFocusBox = t4Vector(0.0f, 0.0f, 0.0f, 1.0f);
    mMainCameraIndex = 0;
    mInTransition = 0;
    mCutOnBeat = 0;
    mUseFocusBox = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", SetupCameraObject__23cScriptObjCameraManagerii);
#ifdef SKIP_ASM
/**
 * Points the camera of track @p ch at the playing entity camera of subtype @p anim, or releases the track for
 * kCameraSubType_None.
 *
 * A track without a camera (mAttachedCameraObject holds -1) takes the first camera object (mpCameraObjects) not in use
 * (mInUse); with none free, or for kCameraSubType_None, nothing happens. kCameraSubType_None unbinds the camera's
 * entity (cScriptObjCamera::SetCameraEntity with 0) and frees the track. Otherwise, unless the camera already shows
 * that subtype (its entity's mSubType), the first of the 9 entity cameras (mEntityCameras) that is playing
 * (cScriptEntity::IsPlaying) with subtype @p anim is bound (cScriptObjCamera::SetCameraEntity); when none is, the track
 * stays as it was.
 *
 * @param ch  the track index (0 or 1)
 * @param anim  the camera subtype, or kCameraSubType_None
 */
void cScriptObjCameraManager::SetupCameraObject(int ch, int anim)
{
    int slot = mAttachedCameraObject[ch];
    if (slot < 0) {
        if (anim == kCameraSubType_None) {
            return;
        }
        for (int i = 0; i < 2; i++) {
            cScriptObjCamera* camera = mpCameraObjects[i];
            if (camera != 0 && camera->mInUse <= 0) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            return;
        }
    }
    if (anim == kCameraSubType_None) {
        mpCameraObjects[slot]->SetCameraEntity(0);
        mAttachedCameraObject[ch] = -1;
        return;
    }
    cScriptEntityCamera* cur = mpCameraObjects[slot]->mpCameraEntity;
    if (cur == 0 || cur->mSubType != anim) {
        int j = 0;
        for (cScriptEntityCamera* cameraEntity = mEntityCameras; ; cameraEntity++, j++) {
            if (j >= 9) {
                return;
            }
            if (cameraEntity->IsPlaying() && cameraEntity->mSubType == anim) {
                mpCameraObjects[slot]->SetCameraEntity(cameraEntity);
                break;
            }
        }
    }
    mAttachedCameraObject[ch] = slot;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", GetCameraObjectByTrack__23cScriptObjCameraManageri);
#ifdef SKIP_ASM
/**
 * Returns the camera object attached to track @p i: the camera slot (+0xD0) named by the track's attachment (+0xDC).
 *
 * @param i  the track index
 * @return the script camera object, or 0 when none is attached
 */
cScriptObjCamera* cScriptObjCameraManager::GetCameraObjectByTrack(int i)
{
    int j = mAttachedCameraObject[i];
    if (j < 0) {
        return 0;
    }
    return mpCameraObjects[j];
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", DoCameraTransition__23cScriptObjCameraManagerP22tSSXFrameCameraManagerf);
#ifdef SKIP_ASM
// PORT: cScriptObjCameraManager::GetCameraObjectByTrack is defined returning int, but it returns a pointer here; bound
// by asm label.

/**
 * Starts the camera transition to the first active camera of a camera-manager frame.
 *
 * For the other track: with a transition-in of 7 or more its camera is released
 * (cScriptObjCameraManager::SetupCameraObject with 9), else its camera's weight is set to 0. The camera's own track is
 * set up for its value (cScriptObjCameraManager::SetupCameraObject). The in-transition flag (mInTransition) is then set
 * unless the transition-in is 8 (cut) or the overlap is 0 frames. For 7 and 9 the transition object
 * (mpTransitionObject) gets SetTransition, and for 1-6 the SetTransition overload with the colour, out and hold
 * frames, with the player using the manager's entity (cScriptDatabaseObject::GetPlayerIDByEntity)
 * and the frames since start; with no transition object the flag is cleared. 0 (blend) needs no object.
 *
 * @param frame  the camera-manager frame (active camera count, active camera list)
 * @param currFrame  the current frame
 */
void cScriptObjCameraManager::DoCameraTransition(tSSXFrameCameraManager* frame, float currFrame)
{
    tActiveCamera* node = frame->pActiveCameraList;
    int bit = node->data.track;
    for (int i = 0; i < 2; i++)
    {
        if (i == bit)
            continue;
        if (node->pCustom->transitionIn >= 7)
        {
            SetupCameraObject(i, 9);
            continue;
        }
        cScriptObjCamera* camera = GetCameraObjectByTrack(i);
        if (camera)
            camera->SetCameraWeight(0.0f);
    }
    SetupCameraObject(bit, node->data.value);
    mInTransition = 0;
    if (node->pCustom->transitionIn == keScriptTransition_Cut)
        return;
    if (node->data.overlapInFrames == 0)
        return;
    mInTransition = 1;
    int k = node->pCustom->transitionIn;
    if (k >= 7)
    {
        cScriptObjTransition** pf = &mpTransitionObject;
        if (*pf == 0)
        {
            mInTransition = 0;
            return;
        }
        int id = cScriptDatabaseObject::GetDatabaseObject()->GetPlayerIDByEntity(this);
        (*pf)->SetTransition(id, (eScriptTransition)node->pCustom->transitionIn,
                             currFrame - (float)node->data.scriptStartFrame, (float)node->data.overlapInFrames, 0.0f,
                             0.0f);
    }
    else if (k > 0)
    {
        cScriptObjTransition** pf = &mpTransitionObject;
        if (*pf == 0)
        {
            mInTransition = 0;
            return;
        }
        int id = cScriptDatabaseObject::GetDatabaseObject()->GetPlayerIDByEntity(this);
        (*pf)->SetTransition(id, (eScriptTransition)node->pCustom->transitionIn, node->pCustom->transitionColour,
                             currFrame - (float)node->data.scriptStartFrame,
                             (float)node->pCustom->transitionOutFrames, (float)node->data.overlapInFrames,
                             (float)node->pCustom->transitionHoldFrames);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", __15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Constructs the base script engine: database part, vtables, global instance pointer, empty script database.
 */
cBXScriptEngine::cBXScriptEngine()
{
    cBXScriptEngine::mpScriptEngine = this;
    mpScriptDatabase = 0;
    mScriptDatabaseSize = 0;
    ResetInstVars();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcammgr", _$_15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Destroys the base script engine: purges it and clears the global instance pointer; the database base's destructor
 * then runs (and frees the object when asked to).
 */
cBXScriptEngine::~cBXScriptEngine()
{
    PurgeBXEngine();
    cBXScriptEngine::mpScriptEngine = 0;
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cBXScriptEngine__cBXScriptEngine(cBXScriptEngine* self, int flags) __asm__("_$_15cBXScriptEngine");
extern "C" void cBXScriptEngine__cBXScriptEngine(cBXScriptEngine* self, int flags)
{
    self->cBXScriptEngine::~cBXScriptEngine();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */
