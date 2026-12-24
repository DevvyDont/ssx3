#include "common.h"
#include "scripter/scriptentitycam.h"
#include "camera/script/scriptalgorithms.h"
#include "camera/script/scriptcontroller.h"
#include "camera/camera.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/ssxscriptengine.h"
#include "camera/cameraalgolist.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "bx/memnew.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("camera/script/scriptcontroller", cScriptCameraController_cScriptCameraController);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
// PORT: operator_new__FUi takes (size, tag, flags, align) here.

/**
 * Constructs the script camera controller with its two ScriptObjCam objects.
 *
 * Each ScriptObjCam (a cScriptObjCamera for the view) registers itself (InitScriptObject). Type 3, not active
 * (IsActive = 0).
 *
 * @param viewIndex  the view index (cCamera_cCamera passes it), handed to each ScriptObjCam
 * @param camera     the owning cCamera
 */
cScriptCameraController::cScriptCameraController(int viewIndex, cCamera* camera) : cCameraController(camera)
{
    int i;
    Type = 3;
    ScriptObj = (cScriptObjCamera**)((void**)operator_new(8, "ScriptObjCamArray", 0, 0));
    for (i = 0; i < 2; i++) {
        ScriptObj[i] = new ("ScriptObjCam", 0, 0) cScriptObjCamera(viewIndex);
        ScriptObj[i]->InitScriptObject();
    }
    IsActive = 0;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptcontroller", _$_23cScriptCameraController);
#ifdef SKIP_ASM
/**
 * Destroys a script camera controller: releases its two script objects; the cCameraController destructor follows.
 *
 * Each of the two script objects in the ScriptObj array is de-initialised (DeInitScriptObject) and deleted, then the
 * array itself is freed.
 */
cScriptCameraController::~cScriptCameraController()
{
    int i;
    for (i = 0; i < 2; i++) {
        ScriptObj[i]->DeInitScriptObject();
        delete ScriptObj[i];
    }
    if (ScriptObj != 0)
        cMemMan_free(ScriptObj);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptcontroller", cScriptCameraController_addCamera);
#ifdef SKIP_ASM
extern "C" cScriptAlgorithm* cScriptManualAlgorithm_cScriptManualAlgorithm(cScriptManualAlgorithm* self);
extern "C" cScriptAlgorithm* cScriptPointAlgorithm_cScriptPointAlgorithm(cScriptPointAlgorithm* self);
extern "C" cScriptAlgorithm* cScriptTargetAlgorithm_cScriptTargetAlgorithm(cScriptTargetAlgorithm* self);
extern "C" cScriptAlgorithm* cScriptRelativeAlgorithm_cScriptRelativeAlgorithm(cScriptRelativeAlgorithm* self);

/**
 * Creates the camera algorithm for a script camera object and adds it to the controller.
 *
 * The kind (eScriptCameraKind, cScriptPlayerEntity_GetType on the object's data) picks a manual, target, subject or
 * algorithmic script camera algorithm; other kinds are ignored. The algorithm is bound to the object, stored at its
 * +0x1C, added as owned (cScriptCameraController_addAlgorithm, probably addAlgorithm) and the controller becomes active (+0x18 = 1).
 *
 * @param cam  the script camera object (cScriptObjCamera)
 */
void cScriptCameraController::addCamera(cScriptObjCamera* cam)
{
    cScriptAlgorithm* ctl;
    switch (cam->mpCameraEntity->mpEntity->GetType())
    {
    case kScriptCam_Manual:
        ctl = new ("Manual Script Camera Algo", 0x20000000, 0) cScriptManualAlgorithm;
        break;
    case kScriptCam_Target:
        ctl = new ("Target Script Camera Algo", 0x20000000, 0) cScriptPointAlgorithm;
        break;
    case kScriptCam_Subject:
        ctl = new ("Subject Script Camera Algo", 0x20000000, 0) cScriptTargetAlgorithm;
        break;
    case kScriptCam_Algorithmic:
        ctl = new ("Algorithmic Script Camera Algo", 0x20000000, 0) cScriptRelativeAlgorithm;
        break;
    default:
        return;
    }
    ctl->setScriptObj(cam);
    cam->mpCameraAlgorithm = ctl;
    addAlgorithm(ctl, true);
    IsActive = 1;
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptcontroller", cScriptCameraController_removeCamera);
#ifdef SKIP_ASM
/**
 * Removes a script camera's algorithm from the controller.
 *
 * Only when the flag at +0x18 is set (cScriptCameraController_addCamera sets it): finds the node of AlgorithmList whose
 * algorithm is the one stored at +0x1C of @p algo, removes it with cCameraAlgoList_remove, and clears the flag when the list
 * is then empty.
 *
 * @param algo  the script camera object (On Tour's cScriptObjCamera)
 */
void cScriptCameraController::removeCamera(cScriptObjCamera* algo)
{
    if (IsActive != 0) {
        cCameraAlgoList* list = AlgorithmList;
        for (cCameraAlgoListNode* n = list->Head; n != 0; n = n->Next) {
            cCameraAlgorithm* target = algo->mpCameraAlgorithm;
            if (n->Algorithm == target) {
                list->remove(n);
                break;
            }
        }
        if (list->Length <= 0)
            IsActive = 0;
    }
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptcontroller", cScriptCameraController_addAlgorithm);
#ifdef SKIP_ASM
/**
 * Adds a camera algorithm to the script controller's list with a full (1.0) blend.
 *
 * Calls cCameraAlgoList_insert on AlgorithmList (+0x8).
 *
 * @param algo  the camera algorithm to add
 * @param deleteAlgorithmOnDestruction  nonzero if removing the node should also destroy the algorithm (On Tour)
 */
void cScriptCameraController::addAlgorithm(cCameraAlgorithm* algo, bool deleteAlgorithmOnDestruction)
{
    AlgorithmList->insert(algo, 1.0f, deleteAlgorithmOnDestruction);
}
#endif

//100%
INCLUDE_ASM("camera/script/scriptcontroller", cScriptCameraController_update);
#ifdef SKIP_ASM
// The list nodes hold the algorithm as a cCameraAlgorithm*; reach cScriptAlgorithm_getScriptObj through this alias.

/**
 * Updates the blend weight of each script camera algorithm and runs it.
 *
 * For each node the weight is smoothstep(t) = 3t^2 - 2t^3 (capped at 1) of the time at +0x18 of the object
 * cScriptAlgorithm_getScriptObj returns for the algorithm; then virtual slot 5 runs the algorithm.
 */
void cScriptCameraController::update()
{
    cCameraAlgoListNode* n = AlgorithmList->Head;
    while (n != 0) {
        float progress = ((cScriptAlgorithm*)n->Algorithm)->getScriptObj()->mWeight;
        float progressSq = progress * progress;
        float smoothed = progressSq * 3.0f - progressSq * 2.0f * progress;
        n->Weight = progress;
        if (smoothed > 1.0f)
            smoothed = 1.0f;
        n->SmoothWeight = smoothed;
        n->Algorithm->update();
        n = n->Next;
    }
}
#endif
