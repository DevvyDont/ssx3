#include "common.h"
#include "scripter/scriptdatabaseobject.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/scriptentity.h"
#include "inseq/scriptplayerentity.h"
#include "scripter/bxscriptengine.h"
#include "bx/memory.h"
#include "scripter/scriptdbobject.h"
#if !RETAIL_VTABLES
#include "scripter/scriptobjcammgr.h"     // the camera manager's class (Pause / ResumeObjScript's host calls)
#endif

// EA's scriptentitycam.cpp starts here: this retail unit is several EA source files in a row (bxscriptengine.cpp,
// scriptobjtransition.cpp, scriptentity.cpp, scriptentitycam.cpp, scriptobj.cpp; see scripter/scriptentitycam.h).
// The camera entity needs scripter/ssxscriptengine.h (the camera headers, tSSXScriptSetupInfo, ScriptEngine and
// cScriptObjCameraManager), and it can only be included here: when it comes first, the inline t2Vector methods it
// reaches through bx/math3d.h make g++ 2.95 compile cBXScriptEngine::Update and ReleaseRequest differently.
#include "scripter/ssxscriptengine.h"

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptentitycam", __19cScriptEntityCamera);
#ifdef SKIP_ASM
/**
 * Constructs a camera script entity: the cScriptEntity base, sub-type 9 (none) and no camera manager.
 */
cScriptEntityCamera::cScriptEntityCamera() : mSubType(9), mpCamManager(0)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptentitycam", OnInSeqLock__19cScriptEntityCameraP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Locks this camera script entity to InSeq player entity @p pEntity and takes its camera sub-type from the entity's
 * data.
 *
 * Runs the base lock (cScriptEntity::OnInSeqLock), then copies the sub-type byte of the entity's camera header into
 * mSubType, picking the header by the entity's type (cScriptPlayerEntity::GetType): GetSSXCameraManualHeader,
 * GetSSXCameraTargetHeader, GetSSXCameraSubjectHeader or GetSSXCameraAlgorithmicHeader. Other types leave it
 * unchanged.
 *
 * @param pEntity  the InSeq player entity
 * @param type  the entity's type (passed to the base lock)
 */
void cScriptEntityCamera::OnInSeqLock(cScriptPlayerEntity* pEntity, int type)
{
    cScriptEntity::OnInSeqLock(pEntity, type);
    switch (pEntity->GetType()) {
    case keSSXEntityType_CameraManual:
        mSubType = GetSSXCameraManualHeader(pEntity)->subType;
        break;
    case keSSXEntityType_CameraTarget:
        mSubType = GetSSXCameraTargetHeader(pEntity)->subType;
        break;
    case keSSXEntityType_CameraSubject:
        mSubType = GetSSXCameraSubjectHeader(pEntity)->subType;
        break;
    case keSSXEntityType_CameraAlgorithmic:
        mSubType = GetSSXCameraAlgorithmicHeader(pEntity)->subType;
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptentitycam", OnInSeqRelease__19cScriptEntityCameraP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Releases this camera script entity's InSeq lock (cScriptEntity::OnInSeqRelease) and resets its sub-type to 9
 * (none).
 *
 * @param pEntity  the InSeq player entity
 * @param type  the entity's type
 */
void cScriptEntityCamera::OnInSeqRelease(cScriptPlayerEntity* pEntity, int type)
{
    cScriptEntity::OnInSeqRelease(pEntity, type);
    mSubType = 9;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptentitycam", IsMatchingEntity__19cScriptEntityCameraP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Returns whether InSeq player entity @p pEntity belongs to this camera's view.
 *
 * Only camera entities (manual, target, subject, algorithmic) can match: then the view index of the script setup info
 * of the entity's owner player (ScriptEngine's GetScriptSetupInfo) must be the camera manager's mViewIndex.
 *
 * @param pEntity  the InSeq player entity
 * @param type  the entity type (eSSXEntityType)
 * @return true on a match
 */
bool cScriptEntityCamera::IsMatchingEntity(cScriptPlayerEntity* pEntity, int type)
{
    if (type > keSSXEntityType_CameraAlgorithmic) {
        return false;
    }
    return ScriptEngine->GetScriptSetupInfo(pEntity->mpOwner)->viewIndex == mpCamManager->mViewIndex;
}
#endif
