#include "common.h"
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

#ifdef SKIP_ASM
struct sCTVec3G {
    float x, y, z;
    sCTVec3G() {}
    sCTVec3G(float a, float b, float c) : x(a), y(b), z(c) {}
};

extern sCTVec3G t3vect_Zero_view __asm__("t3vect_Zero");
// PORT: raw vtable stores stand in for the real virtual classes: the base ctor stores the
// cCTObject vtable first and the derived class's vtable last, where g++ 2.95 sets the
// derived vptr (after the base ctor, before the derived class's members are constructed).
struct sCTBoundObjG {
    sCTVec3G center;    // 0x00
    int f0C;            // 0x0C
    int f10;            // 0x10
    int f14;            // 0x14
    sCTVec3G size;      // 0x18
    void** vtable;      // 0x24
    sCTBoundObjG(const sCTVec3G& s, void** vt)
    {
        vtable = cCTObject_vtbl;
        center = t3vect_Zero_view;
        f0C = 0;
        f10 = 0;
        f14 = 0;
        size = s;
        vtable = vt;
    }
};

struct sCTBoundEllG : sCTBoundObjG {
    int type;           // 0x28
    sCTBoundEllG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTBoundObjEllipse_vtbl) { type = 0; }
};

struct sCTBoundBoxG : sCTBoundObjG {
    int type;           // 0x28
    sCTBoundBoxG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTBoundObjBox_vtbl) { type = 1; }
};

struct sCTVolEllG : sCTBoundObjG {
    int type;           // 0x28
    sCTVolEllG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTVolumeEllipse_vtbl) { type = 0; }
};

struct sCTVolBoxG : sCTBoundObjG {
    int type;           // 0x28
    sCTVolBoxG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTVolumeBox_vtbl) { type = 1; }
};
#endif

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
 * Does nothing: an unreferenced copy of the base camera algorithm's empty snap (slot 3; cCameraAlgorithm_snap in the vtable).
 */
extern "C" void func_001762A0(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762A8);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty snapCurrent (slot 4; cCameraAlgorithm_snapCurrent in the
 * vtable).
 */
extern "C" void func_001762A8(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762B0);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty update (slot 5; cCameraAlgorithm_update in the vtable).
 */
extern "C" void func_001762B0(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762B8);
#ifdef SKIP_ASM
/**
 * Returns pi/4, the default field of view: an unreferenced copy of cCameraAlgorithm_getDefaultView.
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
 * (cCameraAlgorithm_getTargetPos).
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
 * Does nothing: an unreferenced copy of the base camera algorithm's empty getRaceCamFinalPhaseData (cCameraAlgorithm_getRaceCamFinalPhaseData).
 */
extern "C" void func_001762E0(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762E8);
#ifdef SKIP_ASM
/**
 * Does nothing: an unreferenced copy of the base camera algorithm's empty doRaceCamFinalPhase (cCameraAlgorithm_doRaceCamFinalPhase).
 */
extern "C" void func_001762E8(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_001762F0);
#ifdef SKIP_ASM
/**
 * Calls the algorithm's own update (virtual slot 5): an unreferenced copy of cCameraAlgorithm_updateAlgorithm.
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
 * Does nothing: an unreferenced copy of cCameraAlgorithm_notifyMoveZ.
 */
extern "C" void func_00176318(void) {

}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", func_00176320);
#ifdef SKIP_ASM
/**
 * Returns 0: an unreferenced copy of the base camera algorithm's shouldSnapOnUpdate (cCameraAlgorithm_shouldSnapOnUpdate).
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
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cScriptAlgorithm_getTargetPos);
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
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cBoundedAlgorithm_setBoundAction);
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
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cBoundedAlgorithm_getBoundAction);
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
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cScriptCameraController_IsControllerActive);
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

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTObject_pos__FPv);
#ifdef SKIP_ASM
/**
 * Returns the camera-trigger object's position, which sits at the start of the object.
 *
 * @return self
 */
t3Vector* cCTObject::pos()
{
    return &Pos;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTObject_heading__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of a camera trigger object's heading.
 *
 * @return a pointer to the heading, the float at +0x0C
 */
float* cCTObject::heading()
{
    return &Heading;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTObject_pitch__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of a camera trigger object's pitch.
 *
 * @return a pointer to the pitch, the float at +0x10
 */
float* cCTObject::pitch()
{
    return &Pitch;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTObject_roll__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of a camera trigger object's roll.
 *
 * @return a pointer to the roll, the float at +0x14
 */
float* cCTObject::roll()
{
    return &Roll;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTObject_scale__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of a camera trigger object's scale vector.
 *
 * @return a pointer to the scale, the vector at +0x18 (the factory constructors set it to 1, 1, 1)
 */
t3Vector* cCTObject::scale()
{
    return &Scale;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTVolume_cCTVolume);
#ifdef SKIP_ASM
#if RETAIL_VTABLES

// The abstract volume's constructor (cCTObject defaults, then its own vtable), like sCTVolEllG / sCTVolBoxG.
struct sCTVolumeG : sCTBoundObjG {
    sCTVolumeG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTVolume_vtbl) {}
};

/**
 * Constructs a trigger volume base object: the cCTObject defaults plus the abstract volume vtable.
 *
 * Stores the cCTObject vtable cCTObject_vtbl as mVtbl, zeroes Pos (t3vect_Zero) and Heading, Pitch and Roll, sets
 * Scale to (1, 1, 1) and then installs cCTVolume_vtbl, whose slots 6 and 7 (boundBox,
 * containsPoint) are empty and slot 8 is cCTVolume_getBoundaryPointClosestTo. Type is not set. Nothing calls it.
 *
 * @return @p self
 */
extern "C" void* cCTVolume_cCTVolume(cCTVolume* self)
{
    return new (((void*)self)) sCTVolumeG;
}
#else
/**
 * Constructs a trigger volume base object: the cCTObject defaults (cCTObject::cCTObject). Type is not set.
 *
 * cCTVolume is abstract: the ellipse and box volume constructors run this one before setting their Type.
 */
cCTVolume::cCTVolume()
{
}
#endif /* RETAIL_VTABLES */
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTVolumeEllipse_cCTVolumeEllipse);
#ifdef SKIP_ASM
/**
 * Constructs an ellipse trigger volume with default values.
 *
 * The cCTObject defaults (position and angles 0, scale 1), the ellipse volume vtable cCTVolumeEllipse_vtbl at +0x24 and Type
 * (+0x28) 0 (On Tour eCTVolumeEllipse). get_camvolume builds the same object inline for "Camera Sphere Trigger".
 * Nothing calls this copy.
 *
 * @return @p self
 */
extern "C" void* cCTVolumeEllipse_cCTVolumeEllipse(cCTVolumeEllipse* self)
{
#if RETAIL_VTABLES
    return new (((void*)self)) sCTVolEllG;
#else
    return new (self) cCTVolumeEllipse;
#endif /* RETAIL_VTABLES */
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTVolumeBox_cCTVolumeBox);
#ifdef SKIP_ASM
/**
 * Constructs a box trigger volume with default values.
 *
 * The cCTObject defaults (position and angles 0, scale 1), the box volume vtable cCTVolumeBox_vtbl at +0x24 and Type (+0x28) 1
 * (On Tour eCTVolumeBox). get_camvolume builds the same object inline for "Camera Box Trigger". Nothing calls this
 * copy.
 *
 * @return @p self
 */
extern "C" void* cCTVolumeBox_cCTVolumeBox(void* self)
{
#if RETAIL_VTABLES
    return new (self) sCTVolBoxG;
#else
    return new (self) cCTVolumeBox;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTAction_purge__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: a camera trigger action's default purge.
 *
 * Slot 1 of the cCTAction vtable cCTAction_vtbl (the plain switch and none actions). The bounded and spline actions
 * override it with cCTActionBoundedCam_purge and cCTActionSpline_purge, which free their bound object or spline.
 */
void cCTAction::purge()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTBoundObjEllipse_cCTBoundObjEllipse);
#ifdef SKIP_ASM
/**
 * Constructs an ellipse camera bound object with default values.
 *
 * The cCTObject defaults (position and angles 0, scale 1), the ellipse bound-object vtable cCTBoundObjEllipse_vtbl at +0x24 and Type
 * (+0x28) 0 (On Tour eCTBoundObjEllipse). get_camboundobj builds the same object inline for "Camera Ellipse BoundObj";
 * nothing calls this copy.
 *
 * @return @p self
 */
extern "C" void* cCTBoundObjEllipse_cCTBoundObjEllipse(cCTBoundObjEllipse* self)
{
#if RETAIL_VTABLES
    return new (((void*)self)) sCTBoundEllG;
#else
    return new (self) cCTBoundObjEllipse;
#endif /* RETAIL_VTABLES */
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTBoundObjBox_cCTBoundObjBox);
#ifdef SKIP_ASM
/**
 * Constructs a box camera bound object with default values.
 *
 * The cCTObject defaults (position and angles 0, scale 1), the box bound-object vtable cCTBoundObjBox_vtbl at +0x24 and Type
 * (+0x28) 1 (On Tour eCTBoundObjBox). get_camboundobj builds the same object inline for "Camera Box BoundObj"; nothing
 * calls this copy.
 *
 * @return @p self
 */
extern "C" void* cCTBoundObjBox_cCTBoundObjBox(void* self)
{
#if RETAIL_VTABLES
    return new (self) sCTBoundBoxG;
#else
    return new (self) cCTBoundObjBox;
#endif /* RETAIL_VTABLES */
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTBoundObjLine_cCTBoundObjLine);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
struct sCTBoundLineK : sCTBoundObjG {
    int type;
    sCTVec3G pts[2];
    sCTBoundLineK() __asm__("cCTBoundObjLine_cCTBoundObjLine");
};

/**
 * Constructs a line camera bound object with default values.
 *
 * The cCTObject defaults (position and angles 0, scale 1), the line bound-object vtable cCTBoundObjLine_vtbl at +0x24, Type
 * (+0x28) 2 (On Tour eCTBoundObjLine) and both end points (+0x2C, +0x38) set to t3vect_Zero. get_camboundobj builds the
 * same object inline for "Camera Line BoundObj"; nothing calls this copy.
 */
sCTBoundLineK::sCTBoundLineK() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTBoundObjLine_vtbl)
{
    type = 2;
    pts[0] = t3vect_Zero_view;
    pts[1] = t3vect_Zero_view;
}
#else
/**
 * Constructs a line camera bound object with default values.
 *
 * The cCTObject defaults (position and angles 0, scale 1), Type eCTBoundObjLine and both end points set to
 * t3vect_Zero. get_camboundobj builds the same object for "Camera Line BoundObj".
 */
cCTBoundObjLine::cCTBoundObjLine()
{
    Type = eCTBoundObjLine;
    Point[0] = t3vect_Zero;
    Point[1] = t3vect_Zero;
}
#endif /* RETAIL_VTABLES */
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTBoundObjLine_point1);
#ifdef SKIP_ASM
/**
 * Returns the address of a line bound object's first end point.
 *
 * That is +0x2C (On Tour cCTBoundObjLine::Point[0], in object space). Nothing calls it.
 *
 * @param boundLine  the line bound object (this)
 * @return @p boundLine + 0x2C
 */
extern "C" int cCTBoundObjLine_point1(int boundLine) {
    return boundLine + 44;
}
#endif
//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTBoundObjLine_point2);
#ifdef SKIP_ASM
/**
 * Returns the address of a line bound object's second end point.
 *
 * That is +0x38 (On Tour cCTBoundObjLine::Point[1], in object space). Nothing calls it.
 *
 * @param boundLine  the line bound object (this)
 * @return @p boundLine + 0x38
 */
extern "C" int cCTBoundObjLine_point2(int boundLine) {
    return boundLine + 0x38;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTBoundObjPoint_limitPoint);
#ifdef SKIP_ASM
/**
 * Limits a world point to a point shape, which means replacing it with the shape's position.
 *
 * Writes the shape's position (Pos) with w = 1 into @p point, whatever it held before.
 *
 * @param point  the world point to limit (On Tour t4Vector& worldP); overwritten
 */
void cCTBoundObjPoint::limitPoint(t4Vector& point)
{
    t4Vector worldPoint;
    worldPoint.x = Pos.x;
    worldPoint.y = Pos.y;
    worldPoint.z = Pos.z;
    worldPoint.w = 1.0f;
    point = worldPoint;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTActionBoundedCam_purge);
#ifdef SKIP_ASM
/**
 * Frees a bounded-camera trigger action's bound object.
 *
 * Deletes BoundObj (+0x8) when it is set; the pointer itself is not cleared. Slot 1 of the bounded action vtable
 * cCTActionBoundedCam_vtbl.
 */
void cCTActionBoundedCam::purge()
{
    if (BoundObj != 0) {
        delete BoundObj;
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", cCTActionSpline_purge);
#ifdef SKIP_ASM
/**
 * Frees a spline trigger action's spline.
 *
 * Deletes Spline (+0x8) when it is set; the pointer itself is
 * not cleared. Slot 1 of the spline action vtable cCTActionSpline_vtbl.
 */
void cCTActionSpline::purge()
{
    if (Spline != 0) {
        delete Spline;
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/all_in_one_trigger", descend);
#ifdef SKIP_ASM
/**
 * Runs the camera-trigger collision callback on an octree cell and, recursively, on all its children.
 *
 * For each entry of type 4 (a camera trigger, cCTNode) in the cell's typed list (nodesinside[2]) whose trigger Volume
 * contains the rider's position (volume slot 7 containsPoint; the rider's cBeing slot 5 getPosition), flags the
 * trigger's node in the active list (IsActiveFlag = 1, found with cActiveTriggerList_find) or adds it with
 * cActiveTriggerList_add. Then recurses into each non-null child. Used for cells that lie wholly inside the query box
 * (nash_privy_QueryHelper_helpX, cCameraTriggerMan_checkCollisions).
 *
 * @param node  the octree cell (On Tour Cell)
 * @param ctx  the callback: the active trigger list and the rider (On Tour CameraCollisionCallback)
 */
extern "C" void descend(nash_Cell* node, CameraCollisionCallback* ctx)
{
    cCTNode* entry;
    for (entry = (cCTNode*)node->nodesinside[2].head; entry != 0; entry = entry->next) {
        if (entry->type == kSNT_CameraTrigger) {
            tCameraTrigger* trig = entry->Trigger;
            cBeing& rider = *ctx->rider;
            cCTVolume* volume = trig->Volume;
            if (volume->containsPoint(*rider.getPosition())) {
                cActiveTriggerNode* existing = ctx->ActiveTriggerList->find(trig);
                if (existing) {
                    existing->IsActiveFlag = 1;
                } else {
                    ctx->ActiveTriggerList->add(trig);
                }
            }
        }
    }
    if (node->children[0][0][0]) descend(node->children[0][0][0], ctx);
    if (node->children[0][0][1]) descend(node->children[0][0][1], ctx);
    if (node->children[0][1][0]) descend(node->children[0][1][0], ctx);
    if (node->children[0][1][1]) descend(node->children[0][1][1], ctx);
    if (node->children[1][0][0]) descend(node->children[1][0][0], ctx);
    if (node->children[1][0][1]) descend(node->children[1][0][1], ctx);
    if (node->children[1][1][0]) descend(node->children[1][1][0], ctx);
    if (node->children[1][1][1]) descend(node->children[1][1][1], ctx);
}
#endif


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
