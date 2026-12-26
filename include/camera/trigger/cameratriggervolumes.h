#ifndef CAMERA_TRIGGER_CAMERATRIGGERVOLUMES_H
#define CAMERA_TRIGGER_CAMERATRIGGERVOLUMES_H
#pragma interface

// The shapes of the camera triggers. Each has a position, a heading, a pitch and a roll (radians) and a scale.
//
//   cCTObject
//    +- cCTVolume        where a trigger is: a rider who goes in or out sets it off
//    |   +- cCTVolumeEllipse, cCTVolumeBox
//    +- cCTBoundObj      what a trigger's camera (cCTActionBoundedCam) is kept in
//    |   +- cCTBoundObjEllipse, cCTBoundObjBox, cCTBoundObjLine, cCTBoundObjPoint
//    +- cCTSpline        what a trigger's camera (cCTActionSpline) runs along
//
// The names are EA's, from SSX On Tour's debug data; so are the values of the enums. Where the sizes come from:
// docs/classes/cameratriggervolumes.md.

#include "layout.h"
#include "vtable.h"
#include "bx/boundbox.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"

struct cCTAction;
struct cCTActionBoundedCam;
struct cCTActionNone;
struct cCTActionSpline;
struct cCTActionSwitchCam;

struct cCTObject {
    t3Vector Pos;               // 0x00
    float Heading;              // 0x0C about Z
    float Pitch;                // 0x10 about X
    float Roll;                 // 0x14 about Y
    t3Vector Scale;             // 0x18 half the size

    cCTObject()
    {
        Pos = t3vect_Zero;
        Heading = 0.0f;
        Pitch = 0.0f;
        Roll = 0.0f;
        Scale = t3Vector(1.0f, 1.0f, 1.0f);
    }
    virtual t3Vector& pos() { return Pos; }
    virtual float& heading() { return Heading; }
    virtual float& pitch() { return Pitch; }
    virtual float& roll() { return Roll; }
    virtual t3Vector& scale() { return Scale; }
};

CHECK_OFFSET(cCTObject, Pos, 0x00);
CHECK_OFFSET(cCTObject, Heading, 0x0C);
CHECK_OFFSET(cCTObject, Pitch, 0x10);
CHECK_OFFSET(cCTObject, Roll, 0x14);
CHECK_OFFSET(cCTObject, Scale, 0x18);
CHECK_SIZE(cCTObject, 0x28);
RETAIL_VTABLE_ALIAS("_vt$9cCTObject", "cCTObject_vtbl")

// The numbers a trigger file has for the shapes.
enum eCTVolumeType { eCTVolumeEllipse = 0, eCTVolumeBox = 1, eCTVolumeNum = 2 };
enum eCTBoundObjType {
    eCTBoundObjEllipse = 0, eCTBoundObjBox = 1, eCTBoundObjLine = 2, eCTBoundObjPoint = 3, eCTBoundObjNum = 4
};

struct cCTVolume : cCTObject {
    int Type;                   // 0x28 eCTVolumeType

    cCTVolume() {}
    virtual tBoundBox boundBox() = 0;
    virtual bool containsPoint(const t4Vector& pt) = 0;
    virtual t4Vector getBoundaryPointClosestTo(const t4Vector& pos, const float tolerance_cm);
};

CHECK_OFFSET(cCTVolume, Type, 0x28);
CHECK_SIZE(cCTVolume, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$9cCTVolume", "cCTVolume_vtbl")

struct cCTVolumeEllipse : cCTVolume {
    cCTVolumeEllipse() { Type = eCTVolumeEllipse; }
    virtual tBoundBox boundBox();
    virtual bool containsPoint(const t4Vector& pt);
};

CHECK_SIZE(cCTVolumeEllipse, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$16cCTVolumeEllipse", "cCTVolumeEllipse_vtbl")

struct cCTVolumeBox : cCTVolume {
    cCTVolumeBox() { Type = eCTVolumeBox; }
    virtual tBoundBox boundBox();
    virtual bool containsPoint(const t4Vector& pt);
};

CHECK_SIZE(cCTVolumeBox, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$12cCTVolumeBox", "cCTVolumeBox_vtbl")

struct cCTBoundObj : cCTObject {
    int Type;                   // 0x28 eCTBoundObjType

    cCTBoundObj() {}
    virtual void limitPoint(t4Vector& pt) = 0;      // brings a point into the shape
};

CHECK_OFFSET(cCTBoundObj, Type, 0x28);
CHECK_SIZE(cCTBoundObj, 0x2C);

struct cCTBoundObjEllipse : cCTBoundObj {
    cCTBoundObjEllipse() { Type = eCTBoundObjEllipse; }
    virtual void limitPoint(t4Vector& pt);
};

CHECK_SIZE(cCTBoundObjEllipse, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$18cCTBoundObjEllipse", "cCTBoundObjEllipse_vtbl")

struct cCTBoundObjBox : cCTBoundObj {
    cCTBoundObjBox() { Type = eCTBoundObjBox; }
    virtual void limitPoint(t4Vector& pt);
};

CHECK_SIZE(cCTBoundObjBox, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$14cCTBoundObjBox", "cCTBoundObjBox_vtbl")

struct cCTBoundObjLine : cCTBoundObj {
    t3Vector Point[2];          // 0x2C its ends, in its own space

    cCTBoundObjLine()
    {
        Type = eCTBoundObjLine;
        Point[0] = t3vect_Zero;
        Point[1] = t3vect_Zero;
    }
    t3Vector& point1() { return Point[0]; }
    t3Vector& point2() { return Point[1]; }
    virtual void limitPoint(t4Vector& pt);
    t4Vector worldPoint1();
    t4Vector worldPoint2();
};

CHECK_OFFSET(cCTBoundObjLine, Point, 0x2C);
CHECK_SIZE(cCTBoundObjLine, 0x44);
RETAIL_VTABLE_ALIAS("_vt$15cCTBoundObjLine", "cCTBoundObjLine_vtbl")

struct cCTBoundObjPoint : cCTBoundObj {
    cCTBoundObjPoint() { Type = eCTBoundObjPoint; }
    virtual void limitPoint(t4Vector& worldP) { worldP = t4Vector(Pos, 1.0f); }
};

CHECK_SIZE(cCTBoundObjPoint, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$16cCTBoundObjPoint", "cCTBoundObjPoint_vtbl")

struct cCTSpline : cCTObject {
    t3Vector Point[4];          // 0x28 in its own space

    cCTSpline()
    {
        Point[0] = t3vect_Zero;
        Point[1] = t3vect_Zero;
        Point[2] = t3vect_Zero;
        Point[3] = t3vect_Zero;
    }
    t4Vector worldPoint(int i);
};

CHECK_OFFSET(cCTSpline, Point, 0x28);
CHECK_SIZE(cCTSpline, 0x58);

// Make an object from a trigger file, or fill one in. They move src on and return how many bytes that was.
int get_camvolume(char** src, cCTVolume*& vol);
int get_cCTVolumeEllipse(char** src, cCTVolumeEllipse& ellipse);
int get_cCTVolumeBox(char** src, cCTVolumeBox& box);
int get_camboundobj(char** src, cCTBoundObj*& bound);
int get_cCTBoundObjEllipse(char** src, cCTBoundObjEllipse& ellipse);
int get_cCTBoundObjBox(char** src, cCTBoundObjBox& box);
int get_cCTBoundObjLine(char** src, cCTBoundObjLine& line);
int get_cCTBoundObjPoint(char** src, cCTBoundObjPoint& point);
int get_camspline(char** src, cCTSpline*& spline);
int get_camaction(char** src, cCTAction*& action);
int get_cCTActionBoundedCam(char** src, cCTActionBoundedCam& action);
int get_cCTActionSwitchCam(char** src, cCTActionSwitchCam& action);
int get_cCTActionSpline(char** src, cCTActionSpline& action);
int get_cCTActionNone(char** src, cCTActionNone& action);

float GetMaxElement(const t3Vector& v);

#endif /* CAMERA_TRIGGER_CAMERATRIGGERVOLUMES_H */
