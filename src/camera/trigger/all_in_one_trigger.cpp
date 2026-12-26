#include "common.h"
#ifdef SKIP_ASM
#pragma implementation "cameratriggervolumes.h"      // the copies the HEADER_INCLUDE_ASM lines ask for
#pragma implementation "cameratriggeractions.h"
#endif
#include "vtable.h"
#include "worldpainter/worldpainterquery.h"
#include "intersect/bxnash.h"
#include "ai/rider.h"
#include "camera/cameraalgorithms.h"
#include "camera/script/scriptcontroller.h"
#include "camera/trigger/cameratriggeractions.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "camera/script/scriptalgorithms.h"
#include "fe/debugfe.h"
#include "camera/trigger/triggeralgorithms.h"
#include "camera/trigger/cameratriggerman.h"
#include "camera/camera.h"
#include "camera/race/allspinchasealgo.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "camera/trigger/cameratriggerfactory.h"
#include "fe/ovstate.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_00175A20);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
CFM_SAV_DECLARE(cameratrigger)
extern int D_004A4DF0;
/**
 * Runs the static constructors or destructors of this unit's globals (g++'s static initialization and destruction).
 *
 * Only priority 0xFFFF does anything. With @p init set it fills the 56 four-float constants cfm_sav_* (the
 * colour and blend vectors every unit of this kind sets up; nothing else in the ELF reads these copies), sets the word
 * D_004A4DF0 to all ones (its low byte, then the upper 24 bits) and constructs the camera trigger manager
 * gCamTriggerMan. With @p init clear it destroys gCamTriggerMan. func_00176A28 calls it with (1, 0xFFFF) and func_00176A48 with (0,
 * 0xFFFF).
 *
 * @param init  1 to construct, 0 to destroy
 * @param prio  the init priority; only 0xFFFF is handled
 */
void func_00175A20(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init) {
            CFM_SAV_CONSTRUCT(cameratrigger);
            *(char*)&D_004A4DF0 = -1;
            D_004A4DF0 = (D_004A4DF0 & 0xFF) | 0xFFFFFF00u;
            new (&gCamTriggerMan) cCameraTriggerMan;
        } else {
            gCamTriggerMan.~cCameraTriggerMan();
        }
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCameraAlgorithm__cCameraAlgorithm1);
#ifdef SKIP_ASM
/**
 * Destroys a camera algorithm base object: an unreferenced copy of cCameraAlgorithm__cCameraAlgorithm.
 *
 * Restores cCameraAlgorithm's vtable cCameraAlgorithm_vtbl at +0x10 and frees the object when bit 0 of @p flags is set. Nothing
 * calls it or stores its address; g++ emitted this unit's copy of the inline destructor.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
extern "C" void cCameraAlgorithm__cCameraAlgorithm1(cCameraAlgorithm* self, int flags)
{
    self->cCameraAlgorithm::~cCameraAlgorithm();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762A0);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty snap (slot 3; cCameraAlgorithm::snap in the vtable).
 */
extern "C" void func_001762A0(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762A8);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty snapCurrent (slot 4; cCameraAlgorithm::snapCurrent in the
 * vtable).
 */
extern "C" void func_001762A8(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762B0);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty update (slot 5; cCameraAlgorithm::update in the vtable).
 */
extern "C" void func_001762B0(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762B8);
#ifdef SKIP_ASM
/**
 * Returns pi/4, the default field of view: an unreferenced copy of cCameraAlgorithm::getDefaultView.
 *
 * @return pi/4 (45 degrees in radians)
 */
extern "C" float func_001762B8(void) {
    return 0.7853982f;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762C8);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern long long t4vect_Zero_view __asm__("t4vect_Zero");

/**
 * Returns the zero vector as the target position: an unreferenced copy of the base camera algorithm's getTargetPos
 * (cCameraAlgorithm::getTargetPos).
 *
 * Copies t4vect_Zero into @p result.
 *
 * @param result  receives the vector (hidden return slot)
 * @return @p result
 */
extern "C" long long *func_001762C8(long long *result) {
    *result = t4vect_Zero_view;
    return result;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762E0);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty getRaceCamFinalPhaseData (cCameraAlgorithm::getRaceCamFinalPhaseData).
 */
extern "C" void func_001762E0(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762E8);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty doRaceCamFinalPhase (cCameraAlgorithm::doRaceCamFinalPhase).
 */
extern "C" void func_001762E8(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762F0);
#ifdef SKIP_ASM
/**
 * Calls the algorithm's own update (virtual slot 5): an unreferenced copy of cCameraAlgorithm::updateAlgorithm.
 */
void cCameraAlgorithm::func_001762F0()
{
    update();
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_00176318);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of cCameraAlgorithm::notifyMoveZ.
 */
extern "C" void func_00176318(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_00176320);
#ifdef SKIP_ASM
/**
 * Returns 0: an unreferenced copy of the base camera algorithm's shouldSnapOnUpdate (cCameraAlgorithm::shouldSnapOnUpdate).
 *
 * @return 0 (false)
 */
extern "C" int func_00176320(void) {
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cScriptAlgorithm__cScriptAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a script camera algorithm base: restores cCameraAlgorithm's vtable and frees the object when asked.
 *
 * Stores cCameraAlgorithm_vtbl at +0x10 and calls operator_delete when bit 0 of @p flags is set. Slot 1 of the cScriptAlgorithm
 * vtable cScriptAlgorithm_vtbl.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
// deleting destructor: reset the vtable, free when bit 0 of flags is set
extern "C" void cScriptAlgorithm__cScriptAlgorithm(cScriptAlgorithm* self, int flags)
{
    self->cScriptAlgorithm::~cScriptAlgorithm();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", getTargetPos__16cScriptAlgorithm);
#ifdef SKIP_ASM
/**
 * Returns a script camera algorithm's target position.
 *
 * Copies the 16-byte vector at +0x20 (On Tour cScriptAlgorithm::Target) into the hidden result slot. Slot 6
 * (getTargetPos) of cScriptAlgorithm's vtable cScriptAlgorithm_vtbl and of the four script algorithm vtables
 * (cScriptRelativeAlgorithm_vtbl, cScriptTargetAlgorithm_vtbl, cScriptPointAlgorithm_vtbl,
 * cScriptManualAlgorithm_vtbl).
 *
 * @return the target position
 */
t4Vector cScriptAlgorithm::getTargetPos()
{
    return Target;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", _$_22cScriptManualAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a manual script camera algorithm (it owns nothing); the cCameraAlgorithm part frees it when asked.
 */
cScriptManualAlgorithm::~cScriptManualAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", _$_21cScriptPointAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a point script camera algorithm (it owns nothing); the cCameraAlgorithm part frees it when asked.
 */
cScriptPointAlgorithm::~cScriptPointAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", _$_22cScriptTargetAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a target script camera algorithm (it owns nothing); the cCameraAlgorithm part frees it when asked.
 */
cScriptTargetAlgorithm::~cScriptTargetAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", _$_24cScriptRelativeAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a relative script camera algorithm (it owns nothing); the cCameraAlgorithm part frees it when asked.
 */
cScriptRelativeAlgorithm::~cScriptRelativeAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", setBoundAction__17cBoundedAlgorithmP19cCTActionBoundedCam);
#ifdef SKIP_ASM
/**
 * Sets a bounded camera algorithm's bound action.
 *
 * Stores @p boundAction at +0x80 (On Tour cBoundedAlgorithm::BoundAction). Nothing calls it;
 * cChaseCameraController_createChaseAlgorithmBlend writes the field directly.
 *
 * @param boundAction  the cCTActionBoundedCam to follow
 */
void cBoundedAlgorithm::setBoundAction(cCTActionBoundedCam* boundAction)
{
    BoundAction = boundAction;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", getBoundAction__17cBoundedAlgorithm);
#ifdef SKIP_ASM
/**
 * Returns a bounded camera algorithm's bound action.
 *
 * Loads +0x80 (On Tour cBoundedAlgorithm::BoundAction). Nothing calls it.
 *
 * @return the cCTActionBoundedCam pointer at +0x80
 */
cCTActionBoundedCam* cBoundedAlgorithm::getBoundAction()
{
    return BoundAction;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", IsControllerActive__23cScriptCameraController);
#ifdef SKIP_ASM
/**
 * Returns the word at +0x18 of @p object.
 *
 * An inline accessor emitted with this unit's other copies; nothing calls it or stores its address.
 *
 * @return the 32-bit word at +0x18
 */
int cScriptCameraController::IsControllerActive()
{
    return (IsActive);
}
#endif

HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", pos__9cCTObject);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", heading__9cCTObject);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", pitch__9cCTObject);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", roll__9cCTObject);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", scale__9cCTObject);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", __9cCTVolume);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", __16cCTVolumeEllipse);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", __12cCTVolumeBox);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", purge__9cCTAction);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", __18cCTBoundObjEllipse);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", __14cCTBoundObjBox);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", __15cCTBoundObjLine);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", point1__15cCTBoundObjLine);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", point2__15cCTBoundObjLine);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", limitPoint__16cCTBoundObjPointR8t4Vector);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", purge__19cCTActionBoundedCam);
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", purge__15cCTActionSpline);

#ifdef SKIP_ASM
template void nash::Cell::descend(const CameraCollisionCallback& oncell) const;
#endif
HEADER_INCLUDE_ASM("camera/trigger/all_in_one_trigger", descend__H1Z23CameraCollisionCallback_CQ24nash4CellRCX01_v);

//99.38%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_00176A28__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static constructors: calls func_00175A20 with (1, 0xFFFF).
 *
 * Listed in the global constructor table (word at 0x0043CE48).
 */
void func_00176A28(void* self)
{
    func_00175A20(1, 0xffff);
}
#endif


//99.38%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_00176A48__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static destructors: calls func_00175A20 with (0, 0xFFFF), which destroys gCamTriggerMan.
 *
 * Listed in the global destructor table (word at 0x0043CEE8).
 */
void func_00176A48(void* self)
{
    func_00175A20(0, 0xffff);
}
#endif
