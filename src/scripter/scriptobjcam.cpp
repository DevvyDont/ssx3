#include "common.h"
#include "scripter/scriptobjcamera.h"

#include "bx/mathconst.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/race/racecontroller.h"
#include "camera/script/scriptcontroller.h"
#include "inseq/scriptplayerentity.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "scripter/scriptdatabaseobject.h"
#include "scripter/scriptdbobject.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjcammgr.h"
#include "scripter/ssxscriptengine.h"
#include "units.h"

//100%
INCLUDE_ASM("scripter/scriptobjcam", __16cScriptObjCamerai);
#ifdef SKIP_ASM
cScriptObjCamera::cScriptObjCamera(int viewIndex) : cScriptObject(keScriptObjectType_Camera)
{
    mPlayerID = -1;
    mpCameraManager = 0;
    mpCameraEntity = 0;
    mWeight = 0.0f;
    mBaseTransform.setIdentity();
    mViewIndex = viewIndex;
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", SetCameraManager__16cScriptObjCameraP23cScriptObjCameraManager);
#ifdef SKIP_ASM
void cScriptObjCamera::SetCameraManager(cScriptObjCameraManager* pManager)
{
    mpCameraManager = pManager;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", SetCameraEntity__16cScriptObjCameraP19cScriptEntityCamera);
#ifdef SKIP_ASM
void cScriptObjCamera::SetCameraEntity(cScriptEntityCamera* pCameraEntity)
{
    if (pCameraEntity != 0) {
        int playerID = cScriptDatabaseObject::GetDatabaseObject()->GetPlayerIDByEntity(pCameraEntity);
        if (mpCameraEntity != 0) OnEndObjectUse(mPlayerID);
        mpCameraEntity = pCameraEntity;
        mPlayerID = playerID;
        OnStartObjectUse(playerID);
    } else if (mpCameraEntity != 0) {
        mBaseTransform.setIdentity();
        mBaseRotX = 0.0f;
        mBaseRotY = 0.0f;
        mBaseRotZ = 0.0f;
        OnEndObjectUse(mPlayerID);
        mpCameraEntity = 0;
        mPlayerID = -1;
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", SetCameraWeight__16cScriptObjCameraf);
#ifdef SKIP_ASM
void cScriptObjCamera::SetCameraWeight(float weight)
{
    mWeight = weight;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", IsInUseByPlayer__16cScriptObjCamerai);
#ifdef SKIP_ASM
bool cScriptObjCamera::IsInUseByPlayer(int playerID)
{
    if (mpCameraEntity == 0) return false;
    return cScriptDatabaseObject::GetDatabaseObject()->IsEntityInUseByPlayer(mpCameraEntity->GetDatabaseID(), playerID);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", PauseObjScript__16cScriptObjCamera);
#ifdef SKIP_ASM
void cScriptObjCamera::PauseObjScript()
{
    mpCameraManager->PauseObjScript();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", ResumeObjScript__16cScriptObjCamera);
#ifdef SKIP_ASM
void cScriptObjCamera::ResumeObjScript()
{
    mpCameraManager->ResumeObjScript();
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", OnStartObjectUse__16cScriptObjCamerai);
#ifdef SKIP_ASM
void cScriptObjCamera::OnStartObjectUse(int playerID)
{
    cScriptObject::OnStartObjectUse(playerID);
    if (SSXApp->Game != 0) {
        mWeight = 1.0f;
        CalculateBaseTransform(mpCameraEntity);
        cCamera* camera = SSXApp->Game->ViewMan->PlayerCamera[mViewIndex];
        camera->ScriptController->addCamera(this);
        if (camera->ScriptController->IsActive) camera->setCurrentController(CAMERA_CONTROLLER_SCRIPT);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", OnEndObjectUse__16cScriptObjCamerai);
#ifdef SKIP_ASM
// Gives the view back to the chase camera when no script's camera is left.
void cScriptObjCamera::OnEndObjectUse(int playerID)
{
    cScriptObject::OnEndObjectUse(playerID);
    if (SSXApp->Game != 0) {
        mWeight = 0.0f;
        cCamera* camera = SSXApp->Game->ViewMan->PlayerCamera[mViewIndex];
        camera->ScriptController->removeCamera(this);
        if (!camera->ScriptController->IsActive) {
            camera->setCurrentController(CAMERA_CONTROLLER_CHASE);
            camera->ChaseController->switchCamera_Restart();
            camera->Controller->snapCurrent();
        }
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjcam", CalculateBaseTransform__16cScriptObjCameraP19cScriptEntityCamera);
#ifdef SKIP_ASM
// The entity's own offset and angles, then its anchor's. An algorithmic camera follows a rider and has angles only.
void cScriptObjCamera::CalculateBaseTransform(cScriptEntityCamera* pCameraEntity)
{
    cScriptPlayerEntity* player = pCameraEntity->GetPlayer();
    mBaseTransform.setIdentity();
    mBaseRotX = 0.0f;
    mBaseRotY = 0.0f;
    mBaseRotZ = 0.0f;
    switch (player->GetType()) {
    case keSSXEntityType_CameraManual: {
        tSSXHeaderCameraManual* header = GetSSXCameraManualHeader(player);
        mBaseRotX = deg2rad(header->baseRotX);
        mBaseRotY = deg2rad(header->baseRotY);
        mBaseRotZ = deg2rad(header->baseRotZ);
        t4Vector baseTranslation(header->basePosX, header->basePosY, header->basePosZ, 1.0f);
        t4Matrix localBaseTransform;
        localBaseTransform.setIdentity();
        localBaseTransform.translate(baseTranslation);
        localBaseTransform.rotate(t4vect_ZAxis, -mBaseRotZ);
        localBaseTransform.rotate(t4vect_YAxis, mBaseRotY);
        localBaseTransform.rotate(t4vect_XAxis, mBaseRotX);
        t4Vector anchorTranslation;
        float anchorRotX;
        float anchorRotY;
        float anchorRotZ;
        ScriptEngine->GetAnchorOrientation(header->anchorPos, player->mpOwner, anchorTranslation, anchorRotX,
                                           anchorRotY, anchorRotZ);
        mBaseTransform.translate(anchorTranslation);
        mBaseTransform.rotate(t4vect_ZAxis, -anchorRotZ);
        mBaseTransform.rotate(t4vect_YAxis, anchorRotY);
        mBaseTransform.rotate(t4vect_XAxis, anchorRotX);
        mBaseTransform *= localBaseTransform;
        mBaseRotX += anchorRotX;
        mBaseRotY += anchorRotY;
        mBaseRotZ += anchorRotZ;
        break;
    }
    case keSSXEntityType_CameraTarget: {
        tSSXHeaderCameraTarget* header = GetSSXCameraTargetHeader(player);
        mBaseRotX = deg2rad(header->baseRotX);
        mBaseRotY = deg2rad(header->baseRotY);
        mBaseRotZ = deg2rad(header->baseRotZ);
        t4Vector baseTranslation(header->basePosX, header->basePosY, header->basePosZ, 1.0f);
        t4Matrix localBaseTransform;
        localBaseTransform.setIdentity();
        localBaseTransform.translate(baseTranslation);
        localBaseTransform.rotate(t4vect_ZAxis, -mBaseRotZ);
        localBaseTransform.rotate(t4vect_YAxis, mBaseRotY);
        localBaseTransform.rotate(t4vect_XAxis, mBaseRotX);
        t4Vector anchorTranslation;
        float anchorRotX;
        float anchorRotY;
        float anchorRotZ;
        ScriptEngine->GetAnchorOrientation(header->anchorPos, player->mpOwner, anchorTranslation, anchorRotX,
                                           anchorRotY, anchorRotZ);
        mBaseTransform.translate(anchorTranslation);
        mBaseTransform.rotate(t4vect_ZAxis, -anchorRotZ);
        mBaseTransform.rotate(t4vect_YAxis, anchorRotY);
        mBaseTransform.rotate(t4vect_XAxis, anchorRotX);
        mBaseTransform *= localBaseTransform;
        mBaseRotX += anchorRotX;
        mBaseRotY += anchorRotY;
        mBaseRotZ += anchorRotZ;
        break;
    }
    case keSSXEntityType_CameraSubject: {
        tSSXHeaderCameraSubject* header = GetSSXCameraSubjectHeader(player);
        mBaseRotX = deg2rad(header->baseRotX);
        mBaseRotY = deg2rad(header->baseRotY);
        mBaseRotZ = deg2rad(header->baseRotZ);
        t4Vector baseTranslation(header->basePosX, header->basePosY, header->basePosZ, 1.0f);
        t4Matrix localBaseTransform;
        localBaseTransform.setIdentity();
        localBaseTransform.translate(baseTranslation);
        localBaseTransform.rotate(t4vect_ZAxis, -mBaseRotZ);
        localBaseTransform.rotate(t4vect_YAxis, mBaseRotY);
        localBaseTransform.rotate(t4vect_XAxis, mBaseRotX);
        t4Vector anchorTranslation;
        float anchorRotX;
        float anchorRotY;
        float anchorRotZ;
        ScriptEngine->GetAnchorOrientation(header->anchorPos, player->mpOwner, anchorTranslation, anchorRotX,
                                           anchorRotY, anchorRotZ);
        mBaseTransform.translate(anchorTranslation);
        mBaseTransform.rotate(t4vect_ZAxis, -anchorRotZ);
        mBaseTransform.rotate(t4vect_YAxis, anchorRotY);
        mBaseTransform.rotate(t4vect_XAxis, anchorRotX);
        mBaseTransform *= localBaseTransform;
        mBaseRotX += anchorRotX;
        mBaseRotY += anchorRotY;
        mBaseRotZ += anchorRotZ;
        break;
    }
    case keSSXEntityType_CameraAlgorithmic: {
        tSSXHeaderCameraAlgorithmic* header = GetSSXCameraAlgorithmicHeader(player);
        mBaseRotX = deg2rad(header->baseRotX);
        mBaseRotY = deg2rad(header->baseRotY);
        mBaseRotZ = deg2rad(header->baseRotZ);
        mBaseTransform.rotate(t4vect_ZAxis, -mBaseRotZ);
        mBaseTransform.rotate(t4vect_YAxis, mBaseRotY);
        mBaseTransform.rotate(t4vect_XAxis, mBaseRotX);
        break;
    }
    }
}
#endif
