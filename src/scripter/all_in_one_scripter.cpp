#include "common.h"
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for. The classes with several bases can't be asked
// for that way: the unit would get their type information, which retail doesn't have. It defines theirs itself.
#ifndef HOST // the PC takes the headers' inline functions
#define SCRIPTER_ALL_IN_ONE_SCRIPTER
#endif
#ifdef SKIP_ASM
#pragma implementation "scriptentity.h"
#pragma implementation "scriptentitycam.h"
#pragma implementation "scriptobj.h"
#pragma implementation "scriptobjcamera.h"
#pragma implementation "videngine.h"
#endif
#include "scripter/scriptobjgs.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjevent.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/scriptobj.h"
#include "scripter/scriptobjrider.h"
#include "scripter/scriptentity.h"
#include "scripter/videngine.h"
#include "scripter/scriptobjcammgr.h"
#include "scripter/bxscriptengine.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/ssxscriptengine.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/bxutil.h"
#include "scripter/all_in_one_scripter.h"

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", __sti__all_in_one_scripter_cpp);
#ifdef SKIP_ASM
struct sSlot_3E60 {
    unsigned a : 8;
    unsigned b : 24;
    int c;
    sSlot_3E60(int n) { a = n; b = n; }
};

CFM_SAV_DECLARE(scripter)
WPR_DECLARE(scripter)
extern sSlot_3E60 kAnimIDInvalid_scripter;

/**
 * Runs the static constructors of the scripter unit: colour constants, slot objects and the "NoScript" hash.
 *
 * Builds a slot with -1, 58 four-float constants (cfm_sav_*), 14 slots numbered 0-13 and stores
 * GetHashValue32("NoScript") in kNoScriptHashID. Only acts for the construction pass at the default priority.
 *
 * @param init  nonzero for the construction pass
 * @param prio  initialisation priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void __sti__all_in_one_scripter_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init != 0) {
        new (&kAnimIDInvalid_scripter) sSlot_3E60(-1);
        CFM_SAV_CONSTRUCT(scripter);
        kNullNameField_scripter_word1 = 0;
        kNullNameField_scripter = 0;
        WPR_CONSTRUCT(scripter);
        kNoScriptHashID = GetHashValue32("NoScript");
    }
}
#endif

/**
 * Does nothing: the base cDataManager hook for attached data (slot 2 of cDataManager_vtbl).
 *
 * cSSXScriptEngine replaces it with cSSXScriptEngine::OnAttachData in its cDataManager table (cSSXScriptEngine_cDataManager_vtbl).
 */
extern "C" void cDataManager_OnAttachData(void) {
}

/**
 * Does nothing: the base cDataManager hook for detached data (slot 3 of cDataManager_vtbl).
 *
 * cSSXScriptEngine replaces it with cSSXScriptEngine::OnDetachData in its cDataManager table (cSSXScriptEngine_cDataManager_vtbl).
 */
extern "C" void cDataManager_OnDetachData(void) {
}

/**
 * Does nothing: the base cDataManager hook for data attached from a big file (slot 4 of cDataManager_vtbl).
 *
 * cSSXScriptEngine keeps it (slot 4 of cSSXScriptEngine_cDataManager_vtbl).
 */
extern "C" void cDataManager_OnAttachDataBigFile(void) {
}

/**
 * Does nothing: the base cDataManager hook for data detached from a big file (slot 5 of cDataManager_vtbl).
 *
 * cSSXScriptEngine keeps it (slot 5 of cSSXScriptEngine_cDataManager_vtbl).
 */
extern "C" void cDataManager_OnDetachDataBigFile(void) {
}

HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetObjectType__13cScriptObject);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetObjectID__13cScriptObject);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", IsInUse__13cScriptObject);

/**
 * Does nothing: cBXScriptEngine's per-frame InSeq player update hook (slot 2 of its cInSeqComm table, cBXScriptEngine_cInSeqComm_vtbl).
 *
 * cSSXScriptEngine replaces it with cSSXScriptEngine::OnInSeqUpdate (cSSXScriptEngine_cInSeqComm_vtbl).
 */
void cBXScriptEngine::OnInSeqUpdate(cScriptPlayerMain*, float, float) {
}

/**
 * Does nothing: cBXScriptEngine's hook for an InSeq player that is stopping (slot 3 of its cInSeqComm table,
 * cBXScriptEngine_cInSeqComm_vtbl).
 *
 * cSSXScriptEngine replaces it with cSSXScriptEngine::OnInSeqPlayStopping (cSSXScriptEngine_cInSeqComm_vtbl).
 */
void cBXScriptEngine::OnInSeqPlayStopping(cScriptPlayerMain*) {
}

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", OnInSeqLoop__15cBXScriptEngineP17cScriptPlayerMain);
#ifdef SKIP_ASM
/**
 * Returns 1: the script engine's InSeq loop hook (slot 5 of the cInSeqComm tables cBXScriptEngine_cInSeqComm_vtbl and cSSXScriptEngine_cInSeqComm_vtbl).
 *
 * @return always 1
 */
bool cBXScriptEngine::OnInSeqLoop(cScriptPlayerMain*) {
    return true;
}
#endif

/**
 * Does nothing: the script engine's InSeq remote-disconnect hook (slot 7 of the cInSeqComm tables cBXScriptEngine_cInSeqComm_vtbl and
 * cSSXScriptEngine_cInSeqComm_vtbl).
 */
extern "C" void cBXScriptEngine_OnInSeqRemoteDisconnect(void) {
}

/**
 * Does nothing: the script engine's InSeq remote-message hook (slot 8 of the cInSeqComm tables cBXScriptEngine_cInSeqComm_vtbl and
 * cSSXScriptEngine_cInSeqComm_vtbl).
 */
extern "C" void cBXScriptEngine_OnInSeqRemoteMessageSend(void) {
}

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", cBXScriptEngine_IsInSeqReadyForRemotePlayCommands);
#ifdef SKIP_ASM
/**
 * Returns 1: the script engine's answer to whether InSeq is ready for remote play commands (last slot of the cInSeqComm
 * tables cBXScriptEngine_cInSeqComm_vtbl and cSSXScriptEngine_cInSeqComm_vtbl).
 *
 * @return always 1
 */
extern "C" int cBXScriptEngine_IsInSeqReadyForRemotePlayCommands(void) {
    return 1;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetScriptDatabaseSize__15cBXScriptEngine);
#ifdef SKIP_ASM
/**
 * Returns the engine's mScriptDatabaseSize (+0x2B4), the script slot count SetupBXEngine stores.
 *
 * @return mScriptDatabaseSize
 */
int cBXScriptEngine::GetScriptDatabaseSize()
{
    return (mScriptDatabaseSize);
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", cBXScriptEngine_OnDataUnavailable);
#ifdef SKIP_ASM
/**
 * Returns 0: cBXScriptEngine's default answer when a script's data is not loaded (slot 7 of cBXScriptEngine_vtbl).
 *
 * @return always 0
 */
extern "C" int cBXScriptEngine_OnDataUnavailable(void) {
    return 0;
}
#endif

/**
 * Does nothing: cBXScriptEngine's hook for cancelled pending script data (slot 8 of cBXScriptEngine_vtbl).
 */
extern "C" void cBXScriptEngine_OnPendingDataCancelled(void) {
}

/**
 * Does nothing: cBXScriptEngine's hook for released script data (slot 9 of cBXScriptEngine_vtbl).
 */
extern "C" void cBXScriptEngine_OnScriptDataReleased(void) {
}

/**
 * Does nothing: cBXScriptEngine's hook for a script that starts playing (slot 10 of cBXScriptEngine_vtbl).
 */
extern "C" void cBXScriptEngine_OnStartScript(void) {
}

/**
 * Does nothing: cBXScriptEngine's hook for a script that stops (slot 11 of cBXScriptEngine_vtbl; cSSXScriptEngine keeps
 * it).
 */
extern "C" void cBXScriptEngine_OnStopScript(void) {
}

/**
 * Does nothing: cBXScriptEngine's hook for a released script request (last slot of cBXScriptEngine_vtbl).
 */
extern "C" void cBXScriptEngine_OnReleaseRequest(void) {
}

HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetPlayer__13cScriptEntity);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetDatabaseID__13cScriptEntity);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", SetDatabaseID__13cScriptEntityi);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", ClearDatabaseID__13cScriptEntity);

/**
 * Does nothing: the base script entity's InSeq key-event hook (slot 3 of cScriptEntity_vtbl).
 *
 * cScriptObjGS (cScriptObjGS::OnInSeqKeyEvent) and cScriptObjEvent (cScriptObjEvent::OnInSeqKeyEvent) replace it.
 *
 * @param pEntity  the InSeq player entity
 * @param type  the entity's type
 * @param currFrame  the script frame
 * @param eventBits  the key events that fired
 */
void cScriptEntity::OnInSeqKeyEvent(cScriptPlayerEntity* pEntity, int type, float currFrame, int eventBits)
{
}

/**
 * Does nothing: the base script entity's per-frame InSeq update hook (slot 4 of cScriptEntity_vtbl).
 *
 * The cScriptObjGS, cScriptObjEvent and cScriptObjRider tables keep it.
 *
 * @param pEntity  the InSeq player entity
 * @param type  the entity's type
 * @param currFrame  the script frame
 * @param frameDelta  the frames since the last update
 * @param eventBits  the key events of this update
 */
void cScriptEntity::OnInSeqUpdate(cScriptPlayerEntity* pEntity, int type, float currFrame, float frameDelta,
                                  int eventBits)
{
}

HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", IsMatchingEntity__13cScriptEntityP19cScriptPlayerEntityi);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", SetCameraManager__19cScriptEntityCameraP23cScriptObjCameraManager);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetSubType__19cScriptEntityCamera);

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", _$_23cScriptObjCameraManager);
#if defined(SKIP_ASM) && defined(SCRIPTER_ALL_IN_ONE_SCRIPTER)
cScriptObjCameraManager::~cScriptObjCameraManager()
{
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetViewIndex__23cScriptObjCameraManager);
#ifdef SKIP_ASM
int cScriptObjCameraManager::GetViewIndex()
{
    return mViewIndex;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", _$_12cScriptObjGS);
#if defined(SKIP_ASM) && defined(SCRIPTER_ALL_IN_ONE_SCRIPTER)
cScriptObjGS::~cScriptObjGS()
{
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetNumScriptEntities__12cScriptObjGS);
#ifdef SKIP_ASM
int cScriptObjGS::GetNumScriptEntities()
{
    return 1;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetScriptEntity__12cScriptObjGSi);
#ifdef SKIP_ASM
cScriptEntity* cScriptObjGS::GetScriptEntity(int index)
{
    return this;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", _$_15cScriptObjEvent);
#if defined(SKIP_ASM) && defined(SCRIPTER_ALL_IN_ONE_SCRIPTER)
cScriptObjEvent::~cScriptObjEvent()
{
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetNumScriptEntities__15cScriptObjEvent);
#ifdef SKIP_ASM
int cScriptObjEvent::GetNumScriptEntities()
{
    return 1;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetScriptEntity__15cScriptObjEventi);
#ifdef SKIP_ASM
cScriptEntity* cScriptObjEvent::GetScriptEntity(int index)
{
    return this;
}
#endif

HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", IsVideoEngineBusy__10cVidEngine);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", IsVideoEnginePlaying__10cVidEngine);

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", IsNISActive__16cSSXScriptEngine);
#if defined(SKIP_ASM) && defined(SCRIPTER_ALL_IN_ONE_SCRIPTER)
bool cSSXScriptEngine::IsNISActive()
{
    return mPlayingNISList != keNISList_Num;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetActiveNIS__16cSSXScriptEngine);
#if defined(SKIP_ASM) && defined(SCRIPTER_ALL_IN_ONE_SCRIPTER)
int cSSXScriptEngine::GetActiveNIS()
{
    return mPlayingNISList;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", IsBankAvailable__16cSSXScriptEnginei);
#if defined(SKIP_ASM) && defined(SCRIPTER_ALL_IN_ONE_SCRIPTER)
bool cSSXScriptEngine::IsBankAvailable(int bankNum)
{
    return mScriptDataBanks[bankNum].asyncHandle == 0 && mScriptDataBanks[bankNum].dataBankHandle == 0;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", cScriptObjCamera__cScriptObjCamera);
#ifdef SKIP_ASM
extern "C" void cScriptObject__cScriptObject(cScriptObject* self, int flags) __asm__("_$_13cScriptObject");

/**
 * Destroys a script camera object by handing it straight to the cScriptObject destructor.
 *
 * Slot 1 of cScriptObjCamera_vtbl. The base destructor unregisters the object and frees it when bit 0 of the g++
 * destructor flags is set. cScriptObjTransition__cScriptObjTransition is the same code.
 *
 * @param object  the camera object (its cScriptObject base)
 * @param flags  g++ destructor flags, passed on
 */
extern "C" void cScriptObjCamera__cScriptObjCamera(cScriptObject* object, int flags) {
    cScriptObject__cScriptObject(object, flags);
}
#endif

HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetCameraEntity__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetCameraWeight__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseTransform__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseRotX__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseRotY__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseRotZ__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetViewIndex__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetCameraManager__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetNumScriptEntities__16cScriptObjCamera);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetScriptEntity__16cScriptObjCamerai);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", SetCameraAlgorithm__16cScriptObjCameraP16cScriptAlgorithm);
HEADER_INCLUDE_ASM("scripter/all_in_one_scripter", GetCameraAlgorithm__16cScriptObjCamera);

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", cScriptObjTransition__cScriptObjTransition);
#ifdef SKIP_ASM
/**
 * Destroys a script transition object through the script-object destructor cScriptObject__cScriptObject().
 *
 * That destructor de-initialises the script object if it holds a valid handle and frees it when bit 0 of the flags
 * is set.
 *
 * @param object  the transition object (its cScriptObject base)
 * @param flags  g++ destructor flags, passed on
 */
extern "C" void cScriptObjTransition__cScriptObjTransition(cScriptObject* object, int flags) {
    cScriptObject__cScriptObject(object, flags);
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetTransitionInfo__20cScriptObjTransition);
#ifdef SKIP_ASM
/**
 * Returns a script transition object's transition info (mInfo).
 *
 * @return its transition info
 */
tScriptObjTransitionInfo* cScriptObjTransition::GetTransitionInfo()
{
    return &mInfo;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetCameraManager__20cScriptObjTransition);
#ifdef SKIP_ASM
/**
 * Returns a script transition object's camera manager (+0x10, On Tour's cScriptObjTransition::mpCameraManager).
 *
 * @return its camera manager
 */
cScriptObjCameraManager* cScriptObjTransition::GetCameraManager()
{
    return mpCameraManager;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetNumScriptEntities__20cScriptObjTransition);
#ifdef SKIP_ASM
/**
 * Reports that a script transition object has no script entities.
 *
 * @return always 0
 */
int cScriptObjTransition::GetNumScriptEntities()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetScriptEntity__20cScriptObjTransitioni);
#ifdef SKIP_ASM
/**
 * Returns no script entity for a script transition object.
 *
 * @param index  the entity index (unused)
 * @return always 0
 */
cScriptEntity* cScriptObjTransition::GetScriptEntity(int index)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", _$_15cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Destroys a cScriptObjRider: nothing of its own; g++ puts back its two vtables, runs the cScriptObject base's
 * destructor and frees the object when asked.
 */
cScriptObjRider::~cScriptObjRider()
{
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetNumScriptEntities__15cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Reports that a rider script object has exactly one script entity.
 *
 * @return always 1
 */
int cScriptObjRider::GetNumScriptEntities()
{
    return 1;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetScriptEntity__15cScriptObjRideri);
#ifdef SKIP_ASM
/**
 * Returns the cScriptObjRider itself as its only script entity (its cScriptEntity base at +0x0).
 *
 * Called through slot 7 of the riders' cScriptObject tables (cScriptObjRider_cScriptObject_vtbl and the cRider-derived
 * ones), whose entries move the cScriptObject pointer back by 0xC; the entity index is ignored.
 *
 * @param index  the entity index (unused)
 * @return this object
 */
cScriptEntity* cScriptObjRider::GetScriptEntity(int index)
{
    return this;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseTransform__15cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Returns a script rider object's base transform matrix (On Tour's cScriptObjRider::mBaseTransform).
 *
 * @return mBaseTransform
 */
t4Matrix* cScriptObjRider::GetBaseTransform()
{
    return &mBaseTransform;
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseRotX__15cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Returns a script rider object's base X rotation (float +0x70, On Tour's cScriptObjRider::mBaseRotX).
 *
 * @return its base X rotation
 */
float cScriptObjRider::GetBaseRotX()
{
    return (mBaseRotX);
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseRotY__15cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Returns a script rider object's base Y rotation (float +0x74, On Tour's cScriptObjRider::mBaseRotY).
 *
 * @return its base Y rotation
 */
float cScriptObjRider::GetBaseRotY()
{
    return (mBaseRotY);
}
#endif

//100%
INCLUDE_ASM("scripter/all_in_one_scripter", GetBaseRotZ__15cScriptObjRider);
#ifdef SKIP_ASM
/**
 * Returns a script rider object's base Z rotation (float +0x78, On Tour's cScriptObjRider::mBaseRotZ).
 *
 * @return its base Z rotation
 */
float cScriptObjRider::GetBaseRotZ()
{
    return (mBaseRotZ);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/all_in_one_scripter", func_00284B80);
#ifdef SKIP_ASM
extern "C" void __sti__all_in_one_scripter_cpp(int, int);

/**
 * Runs the unit's static initialisers: calls __sti__all_in_one_scripter_cpp(1, 0xFFFF).
 */
extern "C" void func_00284B80(void) {
    __sti__all_in_one_scripter_cpp(1, 0xFFFF);
}
#endif
