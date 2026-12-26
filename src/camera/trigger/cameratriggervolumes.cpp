#include "common.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/matrixvu.h"
#include "bx/memnew.h"
#include "camera/trigger/cameratriggeractions.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "libc.h"

// The numbers in a trigger file (util/commdata.cpp).
extern "C" int get_uint(char** src, unsigned int& value);
extern "C" int get_float(char** src, float& value);
extern "C" int get_t3Vector(char** src, t3Vector& value);

extern void* cCTObject_vtbl[];

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", limitPoint__18cCTBoundObjEllipseR8t4Vector);
#ifdef SKIP_ASM
// Along the line to the centre, which is not the nearest point.
void cCTBoundObjEllipse::limitPoint(t4Vector& pt)
{
    t4MatrixVU mat = t4mat_Identity;
    mat = mat.scale(t4Vector(1.0f / Scale.x, 1.0f / Scale.y, 1.0f / Scale.z, 1.0f));
    mat.rotate(t4vect_ZAxis, -Heading);
    mat.rotate(t4vect_YAxis, -Roll);
    mat.rotate(t4vect_XAxis, -Pitch);
    mat.translate(t4Vector(-Pos, 1.0f));
    t4Vector transPt = mat * pt;
    transPt.w = 0.0f;
    if (transPt.x * transPt.x + transPt.y * transPt.y + transPt.z * transPt.z < 1.0f) return;
    transPt = Vec4Normalize(transPt);
    transPt.w = 1.0f;
    mat = t4mat_Identity;
    mat.translate(t4Vector(Pos, 1.0f));
    mat.rotate(t4vect_XAxis, Pitch);
    mat.rotate(t4vect_YAxis, Roll);
    mat.rotate(t4vect_ZAxis, Heading);
    mat = mat.scale(t4Vector(Scale, 1.0f));
    pt = mat * transPt;
    pt.w = 1.0f;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", limitPoint__14cCTBoundObjBoxR8t4Vector);
#ifdef SKIP_ASM
void cCTBoundObjBox::limitPoint(t4Vector& pt)
{
    t4MatrixVU mat = t4mat_Identity;
    mat.rotate(t4vect_ZAxis, -Heading);
    mat.rotate(t4vect_YAxis, -Roll);
    mat.rotate(t4vect_XAxis, -Pitch);
    mat.translate(t4Vector(-Pos, 1.0f));
    t4Vector transP = mat * pt;
    transP.w = 1.0f;
    t4Vector minVector = transP - t4Vector(-Scale, 1.0f);
    t4Vector maxVector = transP - t4Vector(Scale, 1.0f);
    static t4Vector Normal[3] = {t4vect_XAxis, t4vect_YAxis, t4vect_ZAxis};
    for (int i = 0; i < 3; i++) {
        t4Vector negNorm = Normal[i] * -1.0f;
        float dotProd = Vec4Dot(negNorm, minVector);
        if (dotProd > 0.0f) transP -= negNorm * dotProd;
        dotProd = Vec4Dot(Normal[i], maxVector);
        if (dotProd > 0.0f) transP -= Normal[i] * dotProd;
    }
    mat = t4mat_Identity;
    mat.translate(t4Vector(Pos, 1.0f));
    mat.rotate(t4vect_XAxis, Pitch);
    mat.rotate(t4vect_YAxis, Roll);
    mat.rotate(t4vect_ZAxis, Heading);
    pt = mat * transP;
    pt.w = 1.0f;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", limitPoint__15cCTBoundObjLineR8t4Vector);
#ifdef SKIP_ASM
// To the nearest point of the line, which goes on past its ends.
void cCTBoundObjLine::limitPoint(t4Vector& pt)
{
    t4MatrixVU mat = t4mat_Identity;
    mat.translate(t4Vector(Pos, 1.0f));
    mat.rotate(t4vect_XAxis, Pitch);
    mat.rotate(t4vect_YAxis, Roll);
    mat.rotate(t4vect_ZAxis, Heading);
    mat = mat.scale(t4Vector(Scale, 1.0f));
    t4Vector worldEndPoint[2];
    worldEndPoint[0] = mat * t4Vector(Point[0], 1.0f);
    worldEndPoint[1] = mat * t4Vector(Point[1], 1.0f);
    t4Vector lineVec = worldEndPoint[1] - worldEndPoint[0];
    float t = Vec4Dot(pt - worldEndPoint[0], lineVec) / Vec4Dot(lineVec, lineVec);
    pt = worldEndPoint[0] + lineVec * t;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", worldPoint1__15cCTBoundObjLine);
#ifdef SKIP_ASM
t4Vector cCTBoundObjLine::worldPoint1()
{
    t4MatrixVU mat = t4mat_Identity;
    mat.translate(t4Vector(Pos, 1.0f));
    mat.rotate(t4vect_XAxis, Pitch);
    mat.rotate(t4vect_YAxis, Roll);
    mat.rotate(t4vect_ZAxis, Heading);
    mat = mat.scale(t4Vector(Scale, 1.0f));
    return mat * t4Vector(Point[0], 1.0f);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", worldPoint2__15cCTBoundObjLine);
#ifdef SKIP_ASM
t4Vector cCTBoundObjLine::worldPoint2()
{
    t4MatrixVU mat = t4mat_Identity;
    mat.translate(t4Vector(Pos, 1.0f));
    mat.rotate(t4vect_XAxis, Pitch);
    mat.rotate(t4vect_YAxis, Roll);
    mat.rotate(t4vect_ZAxis, Heading);
    mat = mat.scale(t4Vector(Scale, 1.0f));
    return mat * t4Vector(Point[1], 1.0f);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", worldPoint__9cCTSplinei);
#ifdef SKIP_ASM
t4Vector cCTSpline::worldPoint(int i)
{
    t4MatrixVU mat = t4mat_Identity;
    mat.translate(t4Vector(Pos, 1.0f));
    mat.rotate(t4vect_XAxis, Pitch);
    mat.rotate(t4vect_YAxis, Roll);
    mat.rotate(t4vect_ZAxis, Heading);
    mat = mat.scale(t4Vector(Scale, 1.0f));
    return mat * t4Vector(Point[i], 1.0f);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camaction__FPPcRP9cCTAction);
#ifdef SKIP_ASM
int get_camaction(char** src, cCTAction*& action)
{
    int type;
    int size = get_uint(src, (unsigned int&)type);
    switch (type) {
    case eCTActionSwitchCam: {
        cCTActionSwitchCam* switchCam = new ("Camera Switch Action", 0, 0) cCTActionSwitchCam;
        size += get_cCTActionSwitchCam(src, *switchCam);
        action = switchCam;
        break;
    }
    case eCTActionBoundedCam: {
        cCTActionBoundedCam* boundedCam = new ("Camera Bound Action", 0, 0) cCTActionBoundedCam;
        size += get_cCTActionBoundedCam(src, *boundedCam);
        action = boundedCam;
        break;
    }
    case eCTActionSpline: {
        cCTActionSpline* spline = new ("Camera Spline Action", 0, 0) cCTActionSpline;
        size += get_cCTActionSpline(src, *spline);
        action = spline;
        break;
    }
    case eCTActionNone: {
        cCTActionNone* none = new ("Camera Action None", 0, 0) cCTActionNone;
        size += get_cCTActionNone(src, *none);
        action = none;
        break;
    }
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionBoundedCam__FPPcR19cCTActionBoundedCam);
#ifdef SKIP_ASM
int get_cCTActionBoundedCam(char** src, cCTActionBoundedCam& action)
{
    int size;
    action.Type = eCTActionBoundedCam;
    size = get_float(src, action.BlendTime);
    size += get_float(src, action.IdealDist);
    size += get_float(src, action.FieldOfView);
    size += get_float(src, action.HeightOffset);
    size += get_float(src, action.PitchOffset);
    size += get_float(src, action.LeadDistance);
    size += get_uint(src, (unsigned int&)action.TargetType);
    size += get_t3Vector(src, action.TargetPoint);
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionSwitchCam__FPPcR18cCTActionSwitchCam);
#ifdef SKIP_ASM
int get_cCTActionSwitchCam(char** src, cCTActionSwitchCam& action)
{
    int size;
    action.Type = eCTActionSwitchCam;
    size = get_float(src, action.BlendTime);
    size += get_uint(src, (unsigned int&)action.SwitchType);
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionSpline__FPPcR15cCTActionSpline);
#ifdef SKIP_ASM
int get_cCTActionSpline(char** src, cCTActionSpline& action)
{
    int size;
    action.Type = eCTActionSpline;
    size = get_float(src, action.BlendTime);
    size += get_float(src, action.FieldOfView);
    size += get_float(src, action.LeadDistance);
    size += get_float(src, action.Time);
    size += get_float(src, action.HeightOffset);
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionNone__FPPcR13cCTActionNone);
#ifdef SKIP_ASM
int get_cCTActionNone(char** src, cCTActionNone& action)
{
    action.Type = eCTActionNone;
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camboundobj__FPPcRP11cCTBoundObj);
#ifdef SKIP_ASM
int get_camboundobj(char** src, cCTBoundObj*& bound)
{
    int type;
    int size = get_uint(src, (unsigned int&)type);
    switch (type) {
    case eCTBoundObjEllipse: {
        cCTBoundObjEllipse* ellipse = new ("Camera Ellipse BoundObj", 0, 0) cCTBoundObjEllipse;
        size += get_cCTBoundObjEllipse(src, *ellipse);
        bound = ellipse;
        break;
    }
    case eCTBoundObjBox: {
        cCTBoundObjBox* box = new ("Camera Box BoundObj", 0, 0) cCTBoundObjBox;
        size += get_cCTBoundObjBox(src, *box);
        bound = box;
        break;
    }
    case eCTBoundObjLine: {
        cCTBoundObjLine* line = new ("Camera Line BoundObj", 0, 0) cCTBoundObjLine;
        size += get_cCTBoundObjLine(src, *line);
        bound = line;
        break;
    }
    case eCTBoundObjPoint: {
        cCTBoundObjPoint* point = new ("Camera Point BoundObj", 0, 0) cCTBoundObjPoint;
        size += get_cCTBoundObjPoint(src, *point);
        bound = point;
        break;
    }
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjEllipse__FPPcR18cCTBoundObjEllipse);
#ifdef SKIP_ASM
int get_cCTBoundObjEllipse(char** src, cCTBoundObjEllipse& ellipse)
{
    int size;
    ellipse.Type = eCTBoundObjEllipse;
    size = get_t3Vector(src, ellipse.pos());
    size += get_t3Vector(src, ellipse.scale());
    size += get_float(src, ellipse.heading());
    size += get_float(src, ellipse.pitch());
    size += get_float(src, ellipse.roll());
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjBox__FPPcR14cCTBoundObjBox);
#ifdef SKIP_ASM
int get_cCTBoundObjBox(char** src, cCTBoundObjBox& box)
{
    int size;
    box.Type = eCTBoundObjBox;
    size = get_t3Vector(src, box.pos());
    size += get_t3Vector(src, box.scale());
    size += get_float(src, box.heading());
    size += get_float(src, box.pitch());
    size += get_float(src, box.roll());
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjLine__FPPcR15cCTBoundObjLine);
#ifdef SKIP_ASM
int get_cCTBoundObjLine(char** src, cCTBoundObjLine& line)
{
    int size;
    line.Type = eCTBoundObjLine;
    size = get_t3Vector(src, line.pos());
    size += get_t3Vector(src, line.scale());
    size += get_float(src, line.heading());
    size += get_float(src, line.pitch());
    size += get_float(src, line.roll());
    size += get_t3Vector(src, line.point1());
    size += get_t3Vector(src, line.point2());
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjPoint__FPPcR16cCTBoundObjPoint);
#ifdef SKIP_ASM
int get_cCTBoundObjPoint(char** src, cCTBoundObjPoint& point)
{
    point.Type = eCTBoundObjPoint;
    return get_t3Vector(src, point.pos());
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camspline__FPPcRP9cCTSpline);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// cCTSpline as retail makes it: with its base's vtable, which g++ gives a class without virtuals of its own only with
// -fno-rtti. With that flag this goes (docs/classes/cameratriggervolumes.md).
struct cCTObjectRetail {
    t3Vector Pos;
    float Heading;
    float Pitch;
    float Roll;
    t3Vector Scale;
    void** vtable;

    cCTObjectRetail()
    {
        vtable = cCTObject_vtbl;
        Pos = t3vect_Zero;
        Heading = 0.0f;
        Pitch = 0.0f;
        Roll = 0.0f;
        Scale = t3Vector(1.0f, 1.0f, 1.0f);
        vtable = cCTObject_vtbl;
    }
};

struct cCTSplineRetail : cCTObjectRetail {
    t3Vector Point[4];

    cCTSplineRetail()
    {
        Point[0] = t3vect_Zero;
        Point[1] = t3vect_Zero;
        Point[2] = t3vect_Zero;
        Point[3] = t3vect_Zero;
    }
};

static inline cCTSpline* newSpline() { return (cCTSpline*)new ("Camera Trigger Spline", 0, 0) cCTSplineRetail; }
#else
static inline cCTSpline* newSpline() { return new ("Camera Trigger Spline", 0, 0) cCTSpline; }
#endif /* RETAIL_VTABLES */

int get_camspline(char** src, cCTSpline*& spline)
{
    int size;
    spline = newSpline();
    size = get_t3Vector(src, spline->pos());
    size += get_t3Vector(src, spline->scale());
    size += get_float(src, spline->heading());
    size += get_float(src, spline->pitch());
    size += get_float(src, spline->roll());
    size += get_t3Vector(src, spline->Point[0]);
    size += get_t3Vector(src, spline->Point[1]);
    size += get_t3Vector(src, spline->Point[2]);
    size += get_t3Vector(src, spline->Point[3]);
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", getBoundaryPointClosestTo__9cCTVolumeRC8t4Vectorf);
#ifdef SKIP_ASM
// The point where the way from the centre through pos leaves the volume, or a little further out. First goes out in
// steps that double until it is outside, then halves the piece between. It would take a logarithm to the base of 2 to
// get to the tolerance; with this one it can be less exact.
t4Vector cCTVolume::getBoundaryPointClosestTo(const t4Vector& pos, const float tolerance_cm)
{
    t4Vector center = boundBox().getCenter();
    const t4Vector outward = pos - center;
    t4Vector outsidePos = pos;
    t4Vector lastInsidePos = center;
    float multiplier = 2.0f;
    while (containsPoint(outsidePos)) {
        lastInsidePos = outsidePos;
        t4Vector newOutward = outward * multiplier;
        outsidePos = center + newOutward;
        multiplier *= 2.0f;
    }
    float initialSeparation = Vec4Length(outsidePos - lastInsidePos);
    int divisions = (int)logf(initialSeparation / tolerance_cm) + 1;
    for (int i = 0; i < divisions; i++) {
        t4Vector testPos = (outsidePos + lastInsidePos) * 0.5f;
        if (containsPoint(testPos)) {
            lastInsidePos = testPos;
        } else {
            outsidePos = testPos;
        }
    }
    return outsidePos;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", boundBox__16cCTVolumeEllipse);
#ifdef SKIP_ASM
tBoundBox cCTVolumeEllipse::boundBox()
{
    float maxDist = GetMaxElement(Scale);
    t3Vector maxVec(maxDist, maxDist, maxDist);
    return tBoundBox(t4Vector(Pos - maxVec, 1.0f), t4Vector(Pos + maxVec, 1.0f));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", containsPoint__16cCTVolumeEllipseRC8t4Vector);
#ifdef SKIP_ASM
bool cCTVolumeEllipse::containsPoint(const t4Vector& pt)
{
    t4MatrixVU mat = t4mat_Identity;
    mat = mat.scale(t4Vector(1.0f / Scale.x, 1.0f / Scale.y, 1.0f / Scale.z, 1.0f));
    mat.rotate(t4vect_ZAxis, -Heading);
    mat.rotate(t4vect_YAxis, -Roll);
    mat.rotate(t4vect_XAxis, -Pitch);
    mat.translate(t4Vector(-Pos, 1.0f));
    t4Vector transPt = mat * pt;
    return transPt.x * transPt.x + transPt.y * transPt.y + transPt.z * transPt.z <= 1.0f;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", boundBox__12cCTVolumeBox);
#ifdef SKIP_ASM
// Too small for a box that is turned: its corners are further out.
tBoundBox cCTVolumeBox::boundBox()
{
    float maxDist = GetMaxElement(Scale);
    t3Vector maxVec(maxDist, maxDist, maxDist);
    return tBoundBox(t4Vector(Pos - maxVec, 1.0f), t4Vector(Pos + maxVec, 1.0f));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", containsPoint__12cCTVolumeBoxRC8t4Vector);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Leaves the roll out, and turns in another order than the other shapes.
bool cCTVolumeBox::containsPoint(const t4Vector& pt)
{
    t4MatrixVU mat = t4mat_Identity;
    mat.rotate(t4vect_XAxis, -Pitch);
    mat.rotate(t4vect_ZAxis, -Heading);
    mat.translate(t4Vector(-Pos, 1.0f));
    t4Vector transPt = mat * pt;
    transPt.w = 1.0f;
    t4Vector minVector = transPt - t4Vector(-Scale, 1.0f);
    t4Vector maxVector = transPt - t4Vector(Scale, 1.0f);
    static t4Vector Normal[3] = {t4vect_XAxis, t4vect_YAxis, t4vect_ZAxis};
    for (int i = 0; i < 3; i++) {
        float dotProd = Vec4Dot(Normal[i] * -1.0f, minVector);
        if (dotProd > 0.0f) return false;
        dotProd = Vec4Dot(Normal[i], maxVector);
        if (dotProd > 0.0f) return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camvolume__FPPcRP9cCTVolume);
#ifdef SKIP_ASM
// Alone among these it goes back over a type it does not know, and gives 0.
int get_camvolume(char** src, cCTVolume*& vol)
{
    int type;
    int size = get_uint(src, (unsigned int&)type);
    switch (type) {
    case eCTVolumeEllipse: {
        cCTVolumeEllipse* ellipse = new ("Camera Sphere Trigger", 0, 0) cCTVolumeEllipse;
        size += get_cCTVolumeEllipse(src, *ellipse);
        vol = ellipse;
        break;
    }
    case eCTVolumeBox: {
        cCTVolumeBox* box = new ("Camera Box Trigger", 0, 0) cCTVolumeBox;
        size += get_cCTVolumeBox(src, *box);
        vol = box;
        break;
    }
    default:
        *src -= size;
        return 0;
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTVolumeEllipse__FPPcR16cCTVolumeEllipse);
#ifdef SKIP_ASM
int get_cCTVolumeEllipse(char** src, cCTVolumeEllipse& ellipse)
{
    int size;
    ellipse.Type = eCTVolumeEllipse;
    size = get_t3Vector(src, ellipse.pos());
    size += get_t3Vector(src, ellipse.scale());
    size += get_float(src, ellipse.heading());
    size += get_float(src, ellipse.pitch());
    size += get_float(src, ellipse.roll());
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTVolumeBox__FPPcR12cCTVolumeBox);
#ifdef SKIP_ASM
int get_cCTVolumeBox(char** src, cCTVolumeBox& box)
{
    int size;
    box.Type = eCTVolumeBox;
    size = get_t3Vector(src, box.pos());
    size += get_t3Vector(src, box.scale());
    size += get_float(src, box.heading());
    size += get_float(src, box.pitch());
    size += get_float(src, box.roll());
    return size;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", GetMaxElement__FRC8t3Vector);
#ifdef SKIP_ASM
float GetMaxElement(const t3Vector& v)
{
    float x = v.x;
    float y = v.y;
    float largest = v.z;
    if (x > y) {
        if (x > largest) return x;
    } else if (y > largest) {
        largest = y;
    }
    return largest;
}
#endif
