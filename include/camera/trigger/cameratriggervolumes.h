#ifndef CAMERA_TRIGGER_CAMERATRIGGERVOLUMES_H
#define CAMERA_TRIGGER_CAMERATRIGGERVOLUMES_H
#pragma interface

// Camera-trigger shapes (EA: d:/ssx/code/source/camera/trigger/cameratriggervolumes.cpp, from the July 2003 preview's
// assert strings). Every trigger shape is a cCTObject: a position, heading/pitch/roll and a scale, with a vtable whose
// slots 1-5 are the cCTObject accessors pos / heading / pitch / roll / scale (all inline in EA's headers; retail keeps
// out-of-line copies cCTObject_pos__FPv .. cCTObject_scale__FPv at 0x176440-0x176460).
//   cCTObject (0x28)                 Pos, Heading, Pitch, Roll, Scale; vptr at 0x24
//    +- cCTVolume (0x2C)             + Type (eCTVolumeType); vtable cCTVolume_vtbl (slots 6-7 __pure_virtual)
//    |   +- cCTVolumeEllipse (0x2C)  "Camera Sphere Trigger", Type 0 (eCTVolumeEllipse); vtable cCTVolumeEllipse_vtbl
//    |   +- cCTVolumeBox (0x2C)      "Camera Box Trigger", Type 1 (not in this header)
//    +- cCTBoundObj (0x2C)           + Type (eCTBoundObjType), slot 6 limitPoint (no retail vtable of its own)
//    |   +- cCTBoundObjEllipse / cCTBoundObjBox (0x2C), cCTBoundObjLine (0x44), cCTBoundObjPoint (0x2C)
//    +- cCTSpline (0x58)             no virtuals of its own: g++ 2.95 shares cCTObject_vtbl (get_camspline stores it)
// Retail vtables (builds/x/vtables/vtables.tsv): cCTObject_vtbl 0x0045C3F0 (5 slots, stored first by every shape ctor),
// cCTVolumeEllipse_vtbl 0x0045C350 (8 slots: the five accessors, 6 boundBox cCTVolumeEllipse_boundBox, 7 containsPoint
// cCTVolumeEllipse_containsPoint, 8 cCTVolume_getBoundaryPointClosestTo).
// Retail code: the camera/trigger/cameratriggervolumes segment (get_camvolume 0x172E18 builds the ellipse inline,
// get_cCTVolumeEllipse 0x172FE0 reads it; boundBox 0x1721C0, containsPoint 0x172278; ctor copy 0x1764E8, uncalled).
//
// Real C++ classes (`#pragma interface`; the equates after the classes bind g++'s vtable names to the retail tables;
// cCTVolume's cCTVolume_vtbl is not equated, and cCTBoundObj has no retail table: both are only ever inline bases).
// Retail builds every shape inline (the get_* factories) and keeps out-of-line copies of the inline ctors; those and
// the factories' construction are written with the views in camera/trigger/cameratriggervolumes.cpp.
// Member names, types and order are On Tour's (offsets equal retail's). Evidence tags:
//   [R] retail ctors: get_camvolume's inline construction (cMemMan_alloc(0x2C, "Camera Sphere Trigger")) and the
//       ctor copy cCTVolumeEllipse_cCTVolumeEllipse;
//   [P] not used: the preview's out-of-line pos/heading/pitch/roll/scale__9cCTObject return `this + N` (no load or
//       store), so tools/layout_xlate.py observes no offset for these classes;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cCTObject 0x28, cCTVolume 0x2C, cCTVolumeEllipse 0x2C).

#include "layout.h"
#include "vtable.h"
#include "ui/uithing.h"     // t3Vector

struct cCTActionBoundedCam;
struct cCTActionSpline;
struct cCTActionSwitchCam;
struct sBoundObjPoint;
struct t4Vector;

struct tBoundBox;           // world/worldview.h
struct sCtmV;               // a t4Vector with constructors (camera/trigger/cameratriggervolumes)
struct t4VectorCtor;        // likewise (camera/trigger/cameratriggervolumes)

// cCTObject (On Tour: 0x28): the base of every camera-trigger shape. Never allocated on its own; 0x28 = its vptr
// (+0x24) + 4, and every derived class's first own member is at 0x28 ([R] cCTVolume/cCTBoundObj Type; [O] cCTSpline).
struct cCTObject {
    t3Vector Pos;               // 0x00 [O]; [R] = t3vect_Zero (ldl/ldr + lw, sdl/sdr + sw); [U] cCTObject_pos returns
                                //      this; the shapes' tests read .x/.y/.z (lwc1)
    float Heading;              // 0x0C [O]; [R] 0 (sw $0); [U] cCTObject_heading returns &Heading
    float Pitch;                // 0x10 [O]; [R] 0 (sw $0); [U] cCTObject_pitch returns &Pitch
    float Roll;                 // 0x14 [O]; [R] 0 (sw $0); [U] cCTObject_roll returns &Roll
    t3Vector Scale;             // 0x18 [O]; [R] (1, 1, 1) (sdl/sdr + sw); [U] cCTObject_scale returns &Scale
    // vptr at 0x24: [R] cCTObject_vtbl, then the derived vtable (both sw); [U] the get_* readers call slots 1-5

    // The virtuals, in retail slot order (cCTObject_vtbl): the member accessors the stream readers fill.
    virtual t3Vector* pos() __asm__("cCTObject_pos__FPv");
    virtual float* heading() __asm__("cCTObject_heading__FPv");
    virtual float* pitch() __asm__("cCTObject_pitch__FPv");
    virtual float* roll() __asm__("cCTObject_roll__FPv");
    virtual t3Vector* scale() __asm__("cCTObject_scale__FPv");
#if !RETAIL_VTABLES
    cCTObject();                // host only (the factories build the objects inline on the PS2)
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cCTObject, Pos, 0x00);
CHECK_OFFSET(cCTObject, Heading, 0x0C);
CHECK_OFFSET(cCTObject, Pitch, 0x10);
CHECK_OFFSET(cCTObject, Roll, 0x14);
CHECK_OFFSET(cCTObject, Scale, 0x18);
CHECK_SIZE(cCTObject, 0x28);
RETAIL_VTABLE_ALIAS("_vt$9cCTObject", "cCTObject_vtbl")

// cCTVolume (retail and On Tour 0x2C): base cCTObject. The abstract trigger volume: a cCTObject plus its shape type.
// cCTVolume::Type. [O] On Tour's enum eCTVolumeType, names and values; [R] get_camvolume builds a "Camera Sphere
// Trigger" for 0 and a "Camera Box Trigger" for 1.
enum eCTVolumeType { eCTVolumeEllipse = 0, eCTVolumeBox = 1, eCTVolumeNum = 2 };
// cCTBoundObj::Type. [O] On Tour's enum eCTBoundObjType, names and values; [R] get_camboundobj builds a "Camera
// Ellipse BoundObj", "Camera Box BoundObj", "Camera Line BoundObj" or "Camera Point BoundObj" for 0..3.
enum eCTBoundObjType {
    eCTBoundObjEllipse = 0, eCTBoundObjBox = 1, eCTBoundObjLine = 2, eCTBoundObjPoint = 3, eCTBoundObjNum = 4
};

// Vtable cCTVolume_vtbl (slots 6 boundBox and 7 containsPoint __pure_virtual, slot 8 cCTVolume_getBoundaryPointClosestTo).
// [R] cCTVolume_cCTVolume (uncalled ctor copy): the cCTObject defaults, cCTObject_vtbl then cCTVolume_vtbl; it leaves Type
// unset. [Staged by views group A.]
struct cCTVolume : cCTObject {
    // inherited from cCTObject (0x00-0x27): Pos, Heading, Pitch, Roll, Scale (the defaults), the vptr (0x24: [R]
    // cCTObject_vtbl, then cCTVolume_vtbl in cCTVolume_cCTVolume)
    int Type;                   // 0x28 [O] eCTVolumeType; [R] the subclass ctors store it (ellipse 0, box 1)

    // The cCTVolume virtuals (slots 6-8; 6 and 7 are __pure_virtual in cCTVolume_vtbl).
    virtual tBoundBox boundBox() = 0;
    virtual bool containsPoint(const t4Vector& point) = 0;
    virtual t4Vector getBoundaryPointClosestTo(const t4Vector& pos, float step)
        __asm__("cCTVolume_getBoundaryPointClosestTo");
#if !RETAIL_VTABLES
    cCTVolume() __asm__("cCTVolume_cCTVolume");    // host only; the volumes' constructors run it
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cCTVolume, Type, 0x28);
CHECK_SIZE(cCTVolume, 0x2C);

// cCTVolumeEllipse (retail and On Tour 0x2C): base cCTVolume <- cCTObject. An ellipsoid trigger volume: the unit
// sphere scaled by Scale, turned by Heading/Roll/Pitch and moved to Pos. No members of its own.
// [R] get_camvolume case 0: cMemMan_alloc(0x2C, "Camera Sphere Trigger"), the cCTObject defaults,
// cCTVolumeEllipse_vtbl and Type 0.
struct cCTVolumeEllipse : cCTVolume {
    // inherited (0x00-0x2B): Pos ([U] boundBox: Pos -/+ the largest scale component; containsPoint translates by
    // -Pos), Heading / Pitch / Roll ([U] containsPoint rotates by minus each), Scale ([U] boundBox passes &Scale to
    // GetMaxElement; containsPoint scales by 1 / Scale), the vptr (0x24: [R] cCTObject_vtbl, then
    // cCTVolumeEllipse_vtbl), Type ([R] 0 = eCTVolumeEllipse; [U] get_cCTVolumeEllipse stores 0 again)

    // The cCTVolume virtuals it implements (cCTVolumeEllipse_vtbl slots 6 and 7).
    virtual tBoundBox boundBox() __asm__("cCTVolumeEllipse_boundBox");
    virtual bool containsPoint(const t4Vector& point) __asm__("cCTVolumeEllipse_containsPoint");
#if !RETAIL_VTABLES
    cCTVolumeEllipse();        // host only (the factories build it inline on the PS2)
#endif /* !RETAIL_VTABLES */
};

CHECK_SIZE(cCTVolumeEllipse, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$16cCTVolumeEllipse", "cCTVolumeEllipse_vtbl")

// cCTVolumeBox (retail and On Tour 0x2C): base cCTVolume <- cCTObject. A box trigger volume: the unit cube scaled,
// turned and moved like the ellipse. No members of its own. [R] get_camvolume case 1: cMemMan_alloc(0x2C, "Camera
// Box Trigger"), cCTVolumeBox_vtbl and Type 1. Its boundBox / containsPoint bodies (camera/trigger/
// cameratriggerfactory) are C functions on views of the object.
struct cCTVolumeBox : cCTVolume {
    // The cCTVolume virtuals it implements (cCTVolumeBox_vtbl slots 6 and 7).
    virtual tBoundBox boundBox() __asm__("cCTVolumeBox_boundBox");
    virtual bool containsPoint(const t4Vector& point) __asm__("cCTVolumeBox_containsPoint");
#if !RETAIL_VTABLES
    cCTVolumeBox();            // host only (the factories build it inline on the PS2)
#endif /* !RETAIL_VTABLES */
};

CHECK_SIZE(cCTVolumeBox, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$12cCTVolumeBox", "cCTVolumeBox_vtbl")

// cCTBoundObj (retail and On Tour 0x2C): base cCTObject. The shape a bounded trigger camera (cCTActionBoundedCam::
// BoundObj) is kept inside. [R] get_camboundobj (camera/trigger/cameratriggervolumes) allocates each kind with its tag
// ("Camera Ellipse BoundObj" 0x2C Type 0, "Camera Box BoundObj" 0x2C Type 1, "Camera Line BoundObj" 0x44,
// "Camera Point BoundObj"), the cCTObject defaults and cCTObject_vtbl then the kind's vtable (cCTBoundObjEllipse_vtbl,
// cCTBoundObjBox_vtbl, cCTBoundObjLine_vtbl); [U] createChaseAlgorithmBlend tests Type == 2 for a line.
struct cCTBoundObj : cCTObject {
    // inherited from cCTObject (0x00-0x27): Pos ([U] limitPoint / worldPoint translate by it), Heading / Pitch / Roll
    // ([U] worldPoint rotates by them), Scale ([U] worldPoint scales by it), the vptr (0x24: [R] cCTObject_vtbl, then
    // the derived vtable)
    int Type;                   // 0x28 [O] eCTBoundObjType; [R] get_camboundobj stores the kind (ellipse 0, box 1);
                                //      [U] createChaseAlgorithmBlend: 2 = line

    // Slot 6: moves @p point onto (or into) the bound shape. [U] cBoundedAlgorithm_update / _snap call it.
    virtual void limitPoint(t4Vector& point) = 0;
};

CHECK_OFFSET(cCTBoundObj, Type, 0x28);
CHECK_SIZE(cCTBoundObj, 0x2C);

// cCTBoundObjEllipse (retail and On Tour 0x2C): base cCTBoundObj <- cCTObject; no members of its own.
// [R] get_camboundobj: cMemMan_alloc(0x2C, "Camera Ellipse BoundObj"), Type 0; [O] limitPoint(cCTBoundObjEllipse*,
// t4Vector&) = retail cCTBoundObjEllipse_limitPoint (reads Pos, Heading/Pitch/Roll, Scale).
struct cCTBoundObjEllipse : cCTBoundObj {
    // inherited (0x00-0x2B): Pos, Heading / Pitch / Roll, Scale, the vptr, Type ([R] 0, sw $0)

    // The cCTBoundObj virtual (cCTBoundObjEllipse_vtbl slot 6).
    virtual void limitPoint(t4Vector& point) __asm__("cCTBoundObjEllipse_limitPoint");
#if !RETAIL_VTABLES
    cCTBoundObjEllipse();      // host only (the factories build it inline on the PS2)
#endif /* !RETAIL_VTABLES */
};

CHECK_SIZE(cCTBoundObjEllipse, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$18cCTBoundObjEllipse", "cCTBoundObjEllipse_vtbl")

// cCTBoundObjBox (retail and On Tour 0x2C): base cCTBoundObj <- cCTObject; no members of its own.
// [R] get_camboundobj: cMemMan_alloc(0x2C, "Camera Box BoundObj"), Type 1. Its limitPoint body
// (camera/trigger/cameratriggervolumes) is a C function on a view of the object on the PS2, the member on the host.
struct cCTBoundObjBox : cCTBoundObj {
    // The cCTBoundObj virtual (cCTBoundObjBox_vtbl slot 6).
    virtual void limitPoint(t4Vector& point) __asm__("cCTBoundObjBox_limitPoint");
#if !RETAIL_VTABLES
    cCTBoundObjBox();          // host only (the factories build it inline on the PS2)
#endif /* !RETAIL_VTABLES */
};

CHECK_SIZE(cCTBoundObjBox, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$14cCTBoundObjBox", "cCTBoundObjBox_vtbl")

// cCTBoundObjLine (retail and On Tour 0x44): base cCTBoundObj <- cCTObject. A segment between two local points.
// [R] get_camboundobj: cMemMan_alloc(0x44, "Camera Line BoundObj"); [O] worldPoint1 / worldPoint2 / limitPoint
// (cCTBoundObjLine*) = retail cCTBoundObjLine_worldPoint1 / _worldPoint2 / _limitPoint (Point[0] at 0x2C, Point[1] at 0x38).
struct cCTBoundObjLine : cCTBoundObj {
    // inherited (0x00-0x2B): Pos, Heading / Pitch / Roll, Scale, the vptr, Type ([U] createChaseAlgorithmBlend: 2 =
    // line)
    t3Vector Point[2];          // 0x2C [O]; [U] worldPoint1 transforms Point[0] (lwc1 0x2C/0x30/0x34), worldPoint2
                                //      Point[1] (0x38/0x3C/0x40)

    // The cCTBoundObj virtual (cCTBoundObjLine_vtbl slot 6).
    virtual void limitPoint(t4Vector& point) __asm__("cCTBoundObjLine_limitPoint");

    // The line's end points Point[0] / Point[1] in world space (the bound object's transform applied).
    sCtmV worldPoint1() __asm__("cCTBoundObjLine_worldPoint1");
    sCtmV worldPoint2() __asm__("cCTBoundObjLine_worldPoint2");
#if !RETAIL_VTABLES
    cCTBoundObjLine() __asm__("cCTBoundObjLine_cCTBoundObjLine");   // host only; the PS2 builds it through a view
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cCTBoundObjLine, Point, 0x2C);
CHECK_SIZE(cCTBoundObjLine, 0x44);
RETAIL_VTABLE_ALIAS("_vt$15cCTBoundObjLine", "cCTBoundObjLine_vtbl")

// cCTBoundObjPoint (retail 0x2C): base cCTBoundObj <- cCTObject; no members of its own: the bound is the point Pos.
// [R] get_camboundobj: cMemMan_alloc(0x2C, "Camera Point BoundObj"), Type 3.
struct cCTBoundObjPoint : cCTBoundObj {
    // The cCTBoundObj virtual (cCTBoundObjPoint_vtbl slot 6).
    virtual void limitPoint(t4Vector& point) __asm__("cCTBoundObjPoint_limitPoint");
#if !RETAIL_VTABLES
    cCTBoundObjPoint();        // host only (the factories build it inline on the PS2)
#endif /* !RETAIL_VTABLES */
};

CHECK_SIZE(cCTBoundObjPoint, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$16cCTBoundObjPoint", "cCTBoundObjPoint_vtbl")

// cCTSpline (retail and On Tour 0x58): base cCTObject. The 4 control points of a spline trigger camera
// (cCTActionSpline::Spline). [R] get_camspline: cMemMan_alloc(0x58, ...); [O] worldPoint(cCTSpline*, int i) = retail
// cCTSpline_worldPoint (transforms Point[i]).
struct cCTSpline : cCTObject {
    // inherited from cCTObject (0x00-0x27): Pos ([U] worldPoint translates by it), Heading / Pitch / Roll ([U]
    // worldPoint rotates by them), Scale ([U] worldPoint scales by it), the vptr (0x24: [R] cCTObject_vtbl, twice)
    t3Vector Point[4];          // 0x28 [O]; [U] cCTSpline_worldPoint reads Point[i] (createChaseAlgorithmBlend asks for 0..3)

    // Point[corner] in world space (the spline's transform applied).
    t4VectorCtor worldPoint(int corner) __asm__("cCTSpline_worldPoint");
#if !RETAIL_VTABLES
    cCTSpline();                // host only (get_camspline builds it inline on the PS2)
#endif /* !RETAIL_VTABLES */
};

CHECK_OFFSET(cCTSpline, Point, 0x28);
CHECK_SIZE(cCTSpline, 0x58);

extern void* cCTBoundObjBox_vtbl[];
extern void* cCTBoundObjEllipse_vtbl[];
extern void* cCTBoundObjLine_vtbl[];
extern void* cCTBoundObjPoint_vtbl[];
extern void* cCTObject_vtbl[];
extern void* cCTVolume_vtbl[];
extern void* cCTVolumeBox_vtbl[];
extern void* cCTVolumeEllipse_vtbl[];

extern "C" int get_camboundobj(void* reader, void** out);
extern "C" int get_cCTActionBoundedCam(void* reader, cCTActionBoundedCam* obj);
extern "C" int get_cCTActionSpline(void* reader, cCTActionSpline* dst);
extern "C" int get_cCTActionSwitchCam(void* reader, cCTActionSwitchCam* dst);
extern "C" int get_cCTBoundObjBox(void* reader, cCTBoundObj* obj);
extern "C" int get_cCTBoundObjEllipse(void* reader, cCTBoundObjEllipse* obj);
extern "C" int get_cCTBoundObjLine(void* reader, cCTBoundObjLine* obj);
int get_cCTActionNone(void* reader, int* outType);
int get_cCTBoundObjPoint(void* self, sBoundObjPoint* obj);

#endif /* CAMERA_TRIGGER_CAMERATRIGGERVOLUMES_H */
