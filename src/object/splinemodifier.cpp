#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "ai/rider.h"
#include "intersect/bxnash.h"
#include "world/worldview.h"
#include "world/instancerecord.h"
#include "object/animframe.h"
#include "bx/appman.h"
#include "bx/math3d.h"
#include "object/animdeltanode.h"
#include "object/railmannode.h"
#include "object/animcombonode.h"
#include "object/splinemodifier.h"
#include "object/physicsmodifier.h"
#include "replay/bxreplayframe.h"
#include "units.h"
#include "render/particle.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/objectinterface.h"
#include "eefpu.h"
#include "object/movenode.h"
#include "object/instancenode.h"
#include "object/instanceman.h"
#include "object/spline3d.h"
#include "object/multisplinemodifier.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "bx/cubicspline.h"
#include "bx/ps2main.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_cSplineModifier1);
#ifdef SKIP_ASM
/**
 * Builds a spline modifier from script data: sets up its spline, speed, start distance and orientation.
 *
 * Sequence, Orient, Heading (degrees, stored in radians), Force (* 100) and ForceTime go to +0x30 to +0x44;
 * the spline is set up from SplineId and the speed through cSplineModifier_setSpeed(). The start distance is
 * 0 (Length for a negative Speed) or a nonzero StartDistance, plus AIrandf(-1, 1) * RandomDistance, reset to
 * 0 when outside [0, Length].
 *
 * Start (+0x54) = Start != 0; Complete, Radius, Dir, DDir, X2 and Y2 are cleared and RootTransformDirty
 * (+0x58) is set.
 *
 * @param desc  the spline data (On Tour const tAddSplineData&)
 */
cSplineModifier::cSplineModifier(tAddSplineData* desc)
{
    Spline.SplineId = 0xFFFFFFFF;
    Spline.Seg = 0;
    Spline.SegIndex = 0;
    Spline.Length = 0.0f;
    Radius = 0.0f;
    SequenceType = desc->Sequence;
    OrientType = desc->Orient;
    HeadTweak = deg2rad(desc->Heading);
    Force = desc->Force * 100.0f;
    ForceTime = desc->ForceTime;
    Spline.init((int)desc->SplineId);
    setSpeed(desc->Speed);
    if (desc->Speed >= 0.0f) {
        OffsetDistance = 0.0f;
    } else {
        OffsetDistance = Spline.Length;
    }
    float zeroF = 0.0f;
    Start = desc->Start != 0;
    Complete = false;
    if (desc->StartDistance != zeroF) {
        OffsetDistance = desc->StartDistance;
    }
    OffsetDistance += AIrandf(-1.0f, 1.0f) * desc->RandomDistance;
    if (OffsetDistance < zeroF || Spline.Length < OffsetDistance) {
        OffsetDistance = zeroF;
    }
    Dir = t4vect_Zero;
    DDir = t4vect_Zero;
    RootTransformDirty = true;
    X2 = 0.0f;
    Y2 = 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_cSplineModifier);
#ifdef SKIP_ASM
/**
 * Rebuilds a spline modifier from a replay frame: reads its 0x50-byte state and its spline, then resets the
 * cached path values.
 *
 * Stores cSplineModifier's vtable, clears the spline (id -1), reads cSplineModifierState into +0x10 and the
 * spline with cSpline_readFromReplayFrame() (+0xD8), zeroes Dir (+0xB0), DDir (+0xC0), X2 and Y2
 * (+0xD0/+0xD4) and sets RootTransformDirty (+0x58) so the transform is rebuilt.
 *
 * @param stream  replay frame to read from (On Tour cBxReplayFrame*)
 */
cSplineModifier::cSplineModifier(cBxReplayFrame* stream)
{
    cSpline* follower = &(*(&Spline));
    Spline.SplineId = 0xFFFFFFFF;
    Spline.Seg = 0;
    Spline.SegIndex = 0;
    Spline.Length = 0;
    stream->read((char*)&BoundBox, 80);
    follower->readFromReplayFrame(stream);
    *(&Dir) = t4vect_Zero;
    *(&DDir) = t4vect_Zero;
    RootTransformDirty = true;
    X2 = 0.0f;
    Y2 = 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_setSpeed);
#ifdef SKIP_ASM
/**
 * Sets the spline modifier's speed: Velocity (+0x48) = speed * 27.7778.
 *
 * 27.7778 is 100000 / 3600, so the input is probably in km/h and Velocity in cm/s.
 *
 * @param speed  the new speed, probably in km/h
 */
void cSplineModifier::setSpeed(float speed)
{
    Velocity = kph2cps(speed);
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_update);
#ifdef SKIP_ASM
/**
 * Advances a spline modifier along its spline and handles reaching either end by its sequence type.
 *
 * While ForceTime (+0x44) is positive it counts down by the tick period and Force (+0x40) accelerates
 * Velocity (+0x48). Unless stopped (Start +0x54 clear or Complete +0x50 set), OffsetDistance (+0x3C) moves by
 * Velocity * tick and RootTransformDirty (+0x58) is set.
 *
 * Past an end, SequenceType (+0x30) 0 and 4 stop there (at 0 or Length - 0.1; Complete set, Start cleared, Velocity
 * reversed), kSplineSeq_PingPong reverses Velocity and any other type wraps around the spline Length (+0xE4).
 * kSplineSeq_PingPong reflects the overshoot at the start (-pos), but at the far end its pos - (pos - (Length - 0.1))
 * comes to Length - 0.1 instead of a reflection.
 */
void cSplineModifier::update()
{
    float zeroF = 0.0f;
    if (zeroF < ForceTime) {
        ForceTime -= cObjectInterface_getUpdateTime();
        Velocity += Force * cObjectInterface_getUpdateTime();
    }
    if (Start == 0) {
        return;
    }
    if (Complete != 0) {
        return;
    }
    float pos = OffsetDistance + Velocity * cObjectInterface_getUpdateTime();
    OffsetDistance = pos;
    if (pos < zeroF) {
        int mode = SequenceType;
        if (mode == 0) {
            Velocity = -Velocity;
            OffsetDistance = zeroF;
            Complete = true;
            Start = 0;
        } else if (mode == kSplineSeq_PingPong) {
            Velocity = -Velocity;
            OffsetDistance = -pos;
        } else if (mode == 4) {
            Velocity = -Velocity;
            OffsetDistance = zeroF;
            Complete = true;
            Start = 0;
        } else {
            OffsetDistance = pos + Spline.Length;
        }
    } else if (Spline.Length <= pos) {
        int mode = SequenceType;
        if (mode == 0) {
            Start = 0;
            Complete = true;
            Velocity = -Velocity;
            OffsetDistance = Spline.Length - 0.1f;
        } else if (mode == kSplineSeq_PingPong) {
            Velocity = -Velocity;
            OffsetDistance = pos - (pos - (Spline.Length - 0.1f));
        } else if (mode == 4) {
            Start = 0;
            Complete = true;
            Velocity = -Velocity;
            OffsetDistance = Spline.Length - 0.1f;
        } else {
            OffsetDistance = pos - Spline.Length;
        }
    }
    RootTransformDirty = true;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_updateRootTransform);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"






extern t3Vector t4vect_ZAxis_view __asm__("t4vect_ZAxis");


static inline float Atan2_9830(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            a += 3.1415927f;
        else
            a -= 3.1415927f;
    }
    return a;
}


/**
 * Rebuilds the spline modifier's transform from the spline's position and direction at its current distance.
 *
 * Evaluates the spline at OffsetDistance (+0x3C) into Pos, Dir and DDir (+0xA0, +0xB0, +0xC0) and caches X2 = Dir.x^2
 * and Y2 = Dir.y^2. OrientType (+0x34) kSplineOrient_Heading or kSplineOrient_HeadingPitch adds yaw and
 * kSplineOrient_Pitch or kSplineOrient_HeadingPitch adds pitch along Dir; that rotation and Pos form Transform (+0x60),
 * turned by HeadTweak (+0x38) about the up axis (t4vect_ZAxis) when it is nonzero. Clears RootTransformDirty (+0x58).
 */
void cSplineModifier::updateRootTransform()
{
    float rx = 0.0f;
    float ry = 0.0f;
    float rz = 0.0f;
    Spline.getPos(OffsetDistance, Pos, Dir, DDir);
    X2 = Dir.x * Dir.x;
    Y2 = Dir.y * Dir.y;
    t4Vector n = Vec4Normalize(Dir);
    if ((unsigned)(OrientType - kSplineOrient_Heading) < 2) {
        rz = ry - Atan2_9830(n.y, n.x);
    }
    if (OrientType == kSplineOrient_Pitch || OrientType == kSplineOrient_HeadingPitch) {
        float len = SqrtF(X2 + Y2);
        ry += Atan2_9830(Dir.z, len);
    }
    t3Vector rot;
    rot.x = rx;
    rot.y = ry;
    rot.z = rz;
    t3Vector pos;
    pos.x = Pos.x;
    pos.y = Pos.y;
    pos.z = Pos.z;
    t4Matrix rotMat;
    t4Matrix copyMat;
    t4Matrix product;
    t4Matrix* rootMat = (&Transform);
    float sc[4][2];
    fSinCos(&sc[0][0], &sc[0][1], rot.x);
    fSinCos(&sc[1][0], &sc[1][1], rot.y);
    fSinCos(&sc[2][0], &sc[2][1], rot.z);
    float sx = sc[0][0];
    float sy = sc[1][0];
    float cx = sc[0][1];
    float sz = sc[2][0];
    float cz = sc[2][1];
    float cy = sc[1][1];
    float sxsy = sx * sy;
    float cxsy = cx * sy;
    float cxsz = cx * sz;
    Transform.row[0].x = cy * cz;
    Transform.row[0].y = -cy * sz;
    Transform.row[0].z = sy;
    Transform.row[0].w = 0.0f;
    Transform.row[1].x = sxsy * cz + cxsz;
    Transform.row[1].y = cx * cz - sxsy * sz;
    Transform.row[1].z = -sx * cy;
    Transform.row[1].w = 0.0f;
    Transform.row[2].x = sx * sz - cxsy * cz;
    Transform.row[2].y = cxsz * sy + sx * cz;
    Transform.row[2].z = cx * cy;
    Transform.row[2].w = 0.0f;
    Transform.row[3].x = pos.x;
    Transform.row[3].y = pos.y;
    Transform.row[3].z = pos.z;
    Transform.row[3].w = 1.0f;
    cSplineModifierState* state = (cSplineModifierState*)&BoundBox; // the cSplineModifierState part (+0x10)
    if (HeadTweak != 0.0f) {
        const t3Vector* axis = &t4vect_ZAxis_view;
        fSinCos(&sc[3][0], &sc[3][1], state->HeadTweak);
        float k = 1.0f - sc[3][1];
        float kx = k * axis->x;
        float ky = k * axis->y;
        float kz = k * axis->z;
        float sX = sc[3][0] * axis->x;
        float sY = sc[3][0] * axis->y;
        float sZ = sc[3][0] * axis->z;
        rotMat.row[0].x = kx * axis->x + sc[3][1];
        rotMat.row[1].x = kx * axis->y + sZ;
        rotMat.row[2].x = kx * axis->z - sY;
        rotMat.row[3].x = 0.0f;
        rotMat.row[0].y = ky * axis->x - sZ;
        rotMat.row[1].y = ky * axis->y + sc[3][1];
        rotMat.row[2].y = ky * axis->z + sX;
        rotMat.row[3].y = 0.0f;
        rotMat.row[0].z = kz * axis->x + sY;
        rotMat.row[1].z = kz * axis->y - sX;
        rotMat.row[2].z = kz * axis->z + sc[3][1];
        rotMat.row[3].z = 0.0f;
        rotMat.row[0].w = 0.0f;
        rotMat.row[1].w = 0.0f;
        rotMat.row[2].w = 0.0f;
        rotMat.row[3].w = 1.0f;
        t4Matrix* tp = &copyMat;
        Mat4MulVolatile(&product, rootMat, &rotMat);
        Mat4CopyVolatile(tp, &product);
        Mat4CopyVolatile(rootMat, tp);
    }
    RootTransformDirty = false;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_updateIntersectInfo);
#ifdef SKIP_ASM
/**
 * Adds the spline modifier's motion to an intersect info: the velocity at the hit point and the angular
 * velocity.
 *
 * Does nothing unless the modifier is moving (Start set, Complete clear). The linear part is the normalised
 * Dir times Velocity; the angular rate (yaw and pitch rates from Dir, DDir, X2 and Y2, left 0 when |Dir.x| <=
 * 1e-5) is scaled by Velocity and turned into world space by Transform. Ivel gets the linear part plus (Ipos
 * - Pos) x w, and Iangvel gets w.
 *
 * @param body  the intersect info to update (On Tour tIntersectInfo&: Ipos +0x0, Ivel +0x20, Iangvel +0x30)
 */
void cSplineModifier::updateIntersectInfo(tIntersectInfo& body)
{
    cSplineModifierState* state = (cSplineModifierState*)&BoundBox; // the cSplineModifierState part (+0x10)
    if (Start == 0) {
        return;
    }
    if (Complete != 0) {
        return;
    }
    float rateY = 0.0f;
    float rateZ = rateY;
    float dirX = Dir.x;
    if (0.00001f < AbsF(dirX)) {
        float ddirY = DDir.y;
        float ddirX = DDir.x;
        float selfX2 = X2;
        float sum = selfX2 + Y2;
        rateZ = -selfX2 / sum;
        rateZ *= ddirY / dirX - Dir.y * ddirX / selfX2;
        rateY = (1.0f / SqrtF(sum)) * (DDir.z - Dir.z * (ddirX + ddirY) / sum);
    }
    t4Vector vel = Vec4Scale(Vec4Normalize(Dir), state->Velocity);
    t4Vector w;
    w.x = 0.0f;
    w.z = rateZ * Velocity;
    w.y = rateY * Velocity;
    w.w = 0.0f;
    w = Mat4MulVec(&(*(&Transform)), w);
    t4Vector relPos = Vec4Sub(body.Ipos, Pos);
    Vec4AddInPlace(body.Ivel, Vec4Add(vel, Vec3Cross(relPos, w)));
    Vec4AddInPlace(body.Iangvel, w);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/splinemodifier", cSplineModifier_signal);
#ifdef SKIP_ASM
/**
 * Handles a script signal: kSplineSignal_SetSpeed sets the speed and starts, kSplineSignal_Start starts,
 * kSplineSignal_Reverse reverses and starts.
 *
 * Starting clears Complete (+0x50) and sets Start (+0x54); kSplineSignal_Reverse negates Velocity (+0x48). For
 * kSplineSignal_SetSpeed @p value is the speed (cSplineModifier_setSpeed()). Other signals are ignored.
 *
 * @param msg  signal id (On Tour signal)
 * @param value  the signal's value: the speed for kSplineSignal_SetSpeed
 */
void cSplineModifier::signal(int msg, float value)
{
    if (msg == kSplineSignal_SetSpeed) {
        setSpeed(value);
        Complete = false;
        Start = 1;
    } else if (msg == kSplineSignal_Start) {
        Complete = false;
        Start = 1;
    } else if (msg == kSplineSignal_Reverse) {
        Velocity = -Velocity;
        Complete = false;
        Start = 1;
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a spline modifier to a replay frame: its 0x50-byte state (+0x10), then its spline (+0xD8).
 *
 * @param stream  replay frame to write to (On Tour cBxReplayFrame*)
 */
void cSplineModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((char*)&BoundBox, 80);
    Spline.writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_cMultiSplineModifier);
#ifdef SKIP_ASM
// tARGB with a 4-float constructor.
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};
extern "C" void cMultiSplineModifier_setSpeed(cMultiSplineModifier* self, float v);
extern "C" void cMultiSplineModifier_allocInstances(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_allocNodes(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_setupNodes(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_setupOverlapSystem(cMultiSplineModifier* self);

/**
 * Builds a multi-spline modifier from script data: NumModels copies of an instance spaced along a looping
 * spline.
 *
 * Takes NumModels, Orient, Heading (degrees, stored in radians), DrawSpline and the ARGB colour from @p desc,
 * initialises the spline from SplineId, sets the speed (cMultiSplineModifier_setSpeed, On Tour setSpeed) and starts at 0
 * (Length for a negative Speed) or at a nonzero StartDistance, reset to 0 when outside [0, Length].
 *
 * Then allocates the node arrays and instance copies, copies @p model into them, places them, adds them to
 * the overlap octree, and sets FocusCount (+0x34) to 1 when the model's flags (+0x8) have bit 0x100.
 *
 * @param desc   the multi-spline data (On Tour const tAddMultiSplineData&)
 * @param model  the instance to copy along the spline (On Tour tInstanceRecord* inst)
 */
cMultiSplineModifier::cMultiSplineModifier(const tAddMultiSplineData* desc, tInstanceRecord* model)
{
    Instance = (tInstanceRecord*)model;
    Spline.SplineId = 0xFFFFFFFF;
    Spline.Seg = 0;
    Spline.SegIndex = 0;
    Spline.Length = 0.0f;
    Radius = 0.0f;
    NumModels = desc->NumModels;
    OrientType = desc->Orient;
    HeadTweak = deg2rad(desc->Heading);
    Spline.init((int)desc->SplineId);
    setSpeed(desc->Speed);
    if (desc->Speed >= 0.0f) {
        OffsetDistance = 0.0f;
    } else {
        OffsetDistance = Spline.Length;
    }
    DrawPath = desc->DrawSpline != 0;
    float zeroF = 0.0f;
    Colour = tARGBInit(desc->ColourA, desc->ColourR, desc->ColourG, desc->ColourB);
    if (desc->StartDistance != zeroF) {
        OffsetDistance = desc->StartDistance;
    }
    if (OffsetDistance < zeroF || Spline.Length < OffsetDistance) {
        OffsetDistance = zeroF;
    }
    allocNodes();
    allocInstances();
    setupNodes();
    updateNodes();
    setupOverlapSystem();
    if (Instance->m_iFlags & 0x100) {
        FocusCount = 1;
    } else {
        FocusCount = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_cMultiSplineModifier1);
#ifdef SKIP_ASM
cInstanceMan* cObjectInterface_getInstanceMan();

/**
 * Rebuilds a multi-spline modifier from a replay frame, re-creating its instance copies by id.
 *
 * Reads the 0x34-byte state (+0x4), the spline (+0x48) and the model instance (readReplayInstance, +0x40),
 * allocates the node arrays, then reads one id per copy and allocates that record with
 * cInstanceMan_allocInstance(). Copies the model into them, re-adds them to the overlap octree and sets
 * RootTransformDirty (+0x30).
 *
 * @param stream  replay frame to read from (On Tour cBxReplayFrame*)
 */
cMultiSplineModifier::cMultiSplineModifier(cBxReplayFrame* stream)
{
    cSpline* follower = &(*(&Spline));
    Spline.SplineId = 0xFFFFFFFF;
    Spline.Seg = 0;
    Spline.SegIndex = 0;
    Spline.Length = 0;
    stream->read((char*)&NumModels, 52);
    follower->readFromReplayFrame(stream);
    Instance = stream->readReplayInstance();
    allocNodes();
    unsigned int id = 0xFFFFFFFF;
    for (int i = 0; i < NumModels; i++) {
        stream->read((char*)&id, 4);
        NodeInst[i] = (tInstanceRecord*)(cInstanceMan_allocInstance(cObjectInterface_getInstanceMan(), id));
    }
    setupNodes();
    setupOverlapSystem();
    RootTransformDirty = 1;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", _$_20cMultiSplineModifier);
#ifdef SKIP_ASM
void cInstanceMan_freeInstance(void* man, void* inst) __asm__("cInstanceMan_freeInstance__FPvT0");

/**
 * Destroys a multi-spline modifier: takes its copies out of the overlap octree and frees its arrays and instance
 * records.
 *
 * restoreOverlapSystem removes copies 1 to n-1 from the Nash octree; AnimMats and Nodes are freed, each copy's record
 * goes back on the instance manager's free list (cInstanceMan_freeInstance, probably On Tour freeInstance) and NodeInst
 * is freed; the cTransformModifier part does the rest and frees it when asked.
 */
cMultiSplineModifier::~cMultiSplineModifier()
{
    restoreOverlapSystem();
    if (AnimMats != 0) {
        cMemMan_free(AnimMats);
    }
    if (Nodes != 0) {
        cMemMan_free(Nodes);
    }
    for (int i = 0; i < NumModels; i++) {
        cInstanceMan_freeInstance(cObjectInterface_getInstanceMan(), (void**)NodeInst[i]);
    }
    if ((void**)NodeInst != 0) {
        cMemMan_free((void**)NodeInst);
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_allocNodes);
#ifdef SKIP_ASM
// PORT: operator_new__FUi is the game's tagged allocator (size, tag, flags, d); bound by asm label
// as operator new[] so the array new-expressions below match.
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

// The element types with EA's empty constructors: each array new keeps its element loop.
struct tAnimMat : t4Matrix {
    tAnimMat() {}
};

struct tMultiNodeElem : tMultiNode {
    tMultiNodeElem() {}
};


/**
 * Allocates a multi-spline modifier's arrays: shared animation matrices, per-copy nodes and per-copy instance
 * pointers.
 *
 * AnimMats (+0x38) gets one 0x40-byte matrix per mesh of the model instance's model ("MultiAnimMats"), Nodes
 * (+0x3C) one 0x60-byte node per copy ("MultiNodes", flags 0xA0000000) and NodeInst (+0x44) one pointer per
 * copy ("NodeInsts").
 *
 */
void cMultiSplineModifier::allocNodes()
{
    cMultiSplineModifier* self = this;
    t4Matrix** pn = &self->AnimMats;
    *pn = new ("MultiAnimMats", 0x20000000, 0) tAnimMat[self->Instance->m_Model->m_iNumMeshes];
    tMultiNode** ps = &self->Nodes;
    *ps = new ("MultiNodes", 0xA0000000, 0) tMultiNodeElem[self->NumModels];
    self->NodeInst = new ("NodeInsts", 0x20000000, 0) tInstanceRecord*[self->NumModels];
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_allocInstances);
#ifdef SKIP_ASM
/**
 * Allocates one instance record from the instance manager for each node of a multi-spline modifier.
 *
 * Fills the array at +0x44 (On Tour NodeInst) with cInstanceMan_allocInstance1() (On Tour cInstanceMan::allocInstance)
 * results, one for each of the +0x4 nodes.
 */
void cMultiSplineModifier::allocInstances()
{
    int i;
    for (i = 0; i < NumModels; i++) {
        NodeInst[i] = (tInstanceRecord*)cInstanceMan_allocInstance1(cObjectInterface_getInstanceMan());
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_setupNodes);
#ifdef SKIP_ASM
/**
 * Fills a multi-spline modifier's instance copies with the data of its model instance.
 *
 * Copy 0 gets the model record's first 0xA0 bytes but keeps its own word at +0x78; the other copies go
 * through cInstanceMan_copyInstance() and then have flag 0x40 cleared, 0x20 set and 0x100 cleared.
 *
 */
void cMultiSplineModifier::setupNodes()
{
    cMultiSplineModifier* self = this;
    int i;
    int keep = ((int)self->NodeInst[0]->m_RID);
    MEM_copy(self->NodeInst[0], ((void*)self->Instance), 160);
    self->NodeInst[0]->m_RID = keep;
    for (i = 1; i < self->NumModels; i++) {
        cObjectInterface_getInstanceMan()->copyInstance(self->NodeInst[i], self->Instance);
        self->NodeInst[i]->m_iFlags = (((unsigned int)self->NodeInst[i]->m_iFlags) & ~0x40) | 0x20;
        self->NodeInst[i]->m_iFlags &= ~0x100u;
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_setSpeed);
#ifdef SKIP_ASM
/**
 * Sets the multi-spline's Velocity to @p speed * 27.7777786 (1000 / 36, as from km/h).
 *
 * @param speed  the new speed
 */
void cMultiSplineModifier::setSpeed(float speed)
{
    Velocity = kph2cps(speed);
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_update);
#ifdef SKIP_ASM
/**
 * Advances a multi-spline modifier's distance along its looping spline and marks its transforms dirty.
 *
 * OffsetDistance (+0x10) moves by Velocity (+0x14) times the tick period and wraps into [0, Length) (+0x54);
 * RootTransformDirty (+0x30) is set.
 */
void cMultiSplineModifier::update()
{
    float newOffset = OffsetDistance + Velocity * cObjectInterface_getUpdateTime();
    OffsetDistance = newOffset;
    if (newOffset < 0.0f) {
        OffsetDistance = newOffset + Spline.Length;
    } else if (newOffset >= Spline.Length) {
        OffsetDistance = newOffset - Spline.Length;
    }
    RootTransformDirty = 1;
}
#endif

extern "C" void* cMultiSplineModifier_updateNodes(cMultiSplineModifier* self);

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_updateRootTransform__FPv);
#ifdef SKIP_ASM
/**
 * Updates the multi-spline modifier's root transform by updating its nodes.
 */
void cMultiSplineModifier::updateRootTransform()
{
    this->updateNodes();
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_setupOverlapSystem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "replay/bxreplayframe.h"
#include "object/transformmodifier.h"

// An octree hash-cell key: depth level and integer cell coordinates.
struct sSmCell { int level; int x, y, z; };

extern "C" void nash_Nash_findkey(void* out, const void* box);


// An overlap-octree node: 2x2x2 children and three item lists.
struct sSmNode {
    sSmNode* child[2][2][2];        // 0x00
    void* lists[3];                 // 0x20
    int empty()
    {
        if (child[0][0][0] || child[0][0][1] || child[0][1][0] || child[0][1][1] || child[1][0][0] ||
            child[1][0][1] || child[1][1][0] || child[1][1][1]) {
            return 0;
        }
        for (int i = 0; i < 3; i++) {
            if (lists[i]) return 0;
        }
        return 1;
    }
};

// One of the overlap world's eight octant roots: its cell key and node.
struct sSmRoot {
    sSmCell cell;                   // 0x00
    sSmNode* node;                  // 0x10
};

// The octant root for a cell, chosen by the signs of its coordinates.
static inline sSmRoot* findRoot(char* w, int x, int y, int z)
{
    sSmRoot* r = (sSmRoot*)w;
    sSmRoot* rx = x >= 0 ? r : r + 4;
    sSmRoot* ry = y >= 0 ? rx : rx + 2;
    sSmRoot* rz = z >= 0 ? ry : ry + 1;
    return rz;
}

// The same, taking the cell (gives different code from the x, y, z form; both are used).
static inline sSmRoot* findRoot(char* w, const sSmCell& c)
{
    sSmRoot* r = (sSmRoot*)w;
    sSmRoot* rx = c.x >= 0 ? r : r + 4;
    sSmRoot* ry = c.y >= 0 ? rx : rx + 2;
    sSmRoot* rz = c.z >= 0 ? ry : ry + 1;
    return rz;
}





struct sSmInst_A5F8 {
    char pad_0x00[0x40];
    t4Vector pos;       // 0x40
};

struct sSub_A5F8 {
    int count;              // 0x4
    char pad_0x8[0x10];
    float radius;           // 0x18
};



static inline t4Vector instPos_A5F8(cMultiSplineModifier* self, int i)
{
    return ((sSmInst_A5F8*)self->NodeInst[i])->pos;
}


static inline void insert_A5F8(char* w, void* item, const void* box)
{
    sSmCell c;
    nash_Nash_findkey(&c, box);
    ((nash_Octant*)findRoot(w, c.x, c.y, c.z))->addnode(0, (nash_Node*)item, (nash_CellKey*)&c);
}

/**
 * Puts every instance copy but the first into the Nash overlap octree, boxed by the model's radius.
 *
 * Gets the model's bound radius from its node (cInstanceNode_getBoundBoxInfo, kept in Radius +0x18; the box
 * itself is discarded), then gives each copy i >= 1 a box of its position (record +0x40) +/- Radius in
 * Nodes[i] (+0x30) and inserts the copy's record into octree list 0 under it.
 *
 */
void cMultiSplineModifier::setupOverlapSystem()
{
    cMultiSplineModifier* self = this;
    char bound[0x20];
    self->Instance->m_pActiveNode->getBoundBoxInfo(*(tBoundBox*)bound, (*(sSub_A5F8*)&self->NumModels).radius);
    sSub_A5F8* sub = (sSub_A5F8*)&self->NumModels;
    for (int i = 1; i < (*(sSub_A5F8*)&self->NumModels).count; i++) {
        t4Vector ext;
        ext.x = sub->radius;
        ext.y = sub->radius;
        ext.z = sub->radius;
        ext.w = 0.0f;
        {
            t4Vector corner;
            Vec4SubOutCopyNoClobber(corner, instPos_A5F8(self, i), ext);
            self->Nodes[i].BoundBox.MinPoint = corner;
            Vec4AddOutCopyNoClobber(corner, instPos_A5F8(self, i), ext);
            self->Nodes[i].BoundBox.MaxPoint = corner;
        }
        void* item = self->NodeInst[i];
        char* w = (char*)cObjectInterface_getNash();
        insert_A5F8(w, item, &self->Nodes[i].BoundBox.MinPoint);
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_restoreOverlapSystem);
#ifdef SKIP_ASM
extern "C" void nash_Nash_findkey_A780(nash_CellKey* out, void* box) __asm__("nash_Nash_findkey");

static inline int octEmpty_A780(nash_Cell* o)
{
    if (o->children[0][0][0] != 0 || o->children[0][0][1] != 0 || o->children[0][1][0] != 0
        || o->children[0][1][1] != 0 || o->children[1][0][0] != 0 || o->children[1][0][1] != 0
        || o->children[1][1][0] != 0 || o->children[1][1][1] != 0) {
        return 0;
    }
    for (int i = 0; i < 3; i++) {
        if (o->nodesinside[i].head != 0) {
            return 0;
        }
    }
    return 1;
}

/**
 * Removes the modifier's segment copies 1 to NumModels - 1 from the Nash overlap octree.
 *
 * For each copy it takes the node NodeInst[i] and its bound box (+0x30 of the copy's 0x60-byte entry in Nodes), counts
 * the removal in the Nash's word at +0xA0, finds the box's key with nash_Nash_findkey, picks one of the eight root
 * octants by the signs of the key's x, y and z and removes the node from that cell with nash_Cell_remnode. A cell left
 * with no children and empty lists is freed and cleared. Copy 0 is not touched. The destructor
 * cMultiSplineModifier__cMultiSplineModifier calls it first; it undoes cMultiSplineModifier_setupOverlapSystem.
 *
 * @param vself  the multi-spline modifier
 */
// Removes every spline segment but the first from the space hash (freeing octree cells that become empty).
void cMultiSplineModifier::restoreOverlapSystem()
{
    for (int i = 1; i < NumModels; i++) {
        void* node = NodeInst[i];
        cBXNash* nash = (cBXNash*)cObjectInterface_getNash();
        nash_Octant* cell = &nash->octant[0][0][0];
        // PORT: the segment array (0x60-byte entries) is indexed with 32-bit integer arithmetic.
        char* box = (char*)(i * 0x60 + (int)Nodes) + 0x30;
        nash->deletecount++;
        nash_CellKey key;
        nash_Nash_findkey_A780(&key, box);
        nash_Octant* cellX = key.x < 0 ? cell + 4 : cell;
        nash_Octant* cellXY = key.y < 0 ? cellX + 2 : cellX;
        nash_Octant* cellXYZ = key.z < 0 ? cellXY + 1 : cellXY;
        nash_Octant* octant = cellXYZ;
        octant->rootcell->remnode(0, (nash_Node*)node, &key, (const nash_CellKey*)octant);
        if (octEmpty_A780(octant->rootcell)) {
            operator_delete((int*)octant->rootcell);
            octant->rootcell = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_updateOverlapSystem);
#ifdef SKIP_ASM
extern "C" void nash_Nash_movenode(void* world, int type, void* id, tBoundBox* box, tBoundBox* old);

static inline t4Vector instPos_A918(cMultiSplineModifier* self, int i)
{
    return *(t4Vector*)&self->NodeInst[i]->m_fmTransform.m[3][0];
}


static inline void setMin_A918(tInstanceRecord* in, const t4Vector& v)
{
    in->m_fvMin.m[0] = v.x;
    in->m_fvMin.m[1] = v.y;
    in->m_fvMin.m[2] = v.z;
}

static inline void setMax_A918(tInstanceRecord* in, const t4Vector& v)
{
    in->m_fvMax.m[0] = v.x;
    in->m_fvMax.m[1] = v.y;
    in->m_fvMax.m[2] = v.z;
}

/**
 * Moves every instance copy but the first to its new place in the Nash overlap octree.
 *
 * Refreshes the transforms first when RootTransformDirty (+0x30) is set (virtual updateRootTransform, slot
 * 3). Each copy's box in Nodes (+0x3C, box at +0x30) becomes its position +/- Radius (+0x18);
 * nash_Nash_movenode() moves it from the old box, and the box is also written to the copy's record (+0x60
 * min, +0x6C max).
 */
void cMultiSplineModifier::updateOverlapSystem()
{
    if (RootTransformDirty != 0) {
        updateRootTransform();
    }
    for (int i = 1; i < NumModels; i++) {
        tBoundBox old = Nodes[i].BoundBox;
        float halfSize = Radius;
        t4Vector ext;
        ext.x = halfSize;
        ext.y = halfSize;
        ext.z = halfSize;
        ext.w = 0.0f;
        (*(&Nodes[i].BoundBox.MinPoint)) = Vec4Sub(instPos_A918(this, i), ext);
        (*(&Nodes[i].BoundBox.MaxPoint)) = Vec4Add(instPos_A918(this, i), ext);
        void* id = ((char*)NodeInst[i]);
        nash_Nash_movenode(cObjectInterface_getNash(), 0, id, &Nodes[i].BoundBox, &old);
        setMin_A918((tInstanceRecord*)NodeInst[i], (*(&Nodes[i].BoundBox.MinPoint)));
        setMax_A918((tInstanceRecord*)NodeInst[i], (*(&Nodes[i].BoundBox.MaxPoint)));
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_incFocusCount__FPv);
#ifdef SKIP_ASM
/**
 * Increments the modifier's FocusCount and returns the new count.
 *
 * cMoveNode_incFocusCount calls it (passing an instance record the body ignores); cMultiSplineModifier_decFocusCount is the reverse.
 *
 * @return the new FocusCount
 */
int cMultiSplineModifier::incFocusCount()
{
    int focusCount = FocusCount + 0x1;
    FocusCount = focusCount;
    return focusCount;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_decFocusCount__FPv);
#ifdef SKIP_ASM
/**
 * Decrements the modifier's FocusCount and returns the new count (no check against going below zero).
 *
 * cMoveNode_decFocusCount calls it (passing an instance record the body ignores); cMultiSplineModifier_incFocusCount is the reverse.
 *
 * @return the new FocusCount
 */
int cMultiSplineModifier::decFocusCount()
{
    int focusCount = FocusCount - 0x1;
    FocusCount = focusCount;
    return focusCount;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_getRootTransform);
#ifdef SKIP_ASM
/**
 * Returns the transform matrix of an instance moved by the multi-spline modifier.
 *
 * When the dirty flag (+0x30) is set, first calls the virtual updateRootTransform() (slot 3). For the
 * modifier's own instance (+0x40, On Tour Instance), asks that instance's node (+0xC) through its virtual slot
 * 24, which by default returns its instance record + 0x10; any other record gets its own matrix at +0x10.
 *
 * @param item  the instance record (On Tour tInstanceRecord*)
 * @return the transform matrix
 */
const t4Matrix* cMultiSplineModifier::getRootTransform1(tInstanceRecord* item)
{
    if (RootTransformDirty != 0) {
        updateRootTransform();
    }
    if (item == Instance) {
        cInstanceNode* obj = item->m_pActiveNode;
        return obj->getRootTransform();
    }
    return (const t4Matrix*)&item->m_fmTransform;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_getAnimMats);
#ifdef SKIP_ASM
/**
 * Returns the animation matrices to draw an instance with: the model's own, or ones built for a copy.
 *
 * For the model instance (+0x40) it asks the instance's node (+0xC): getAnimMats (slot 27) when hasAnimMats
 * (slot 26) says so, else 0. For a copy, the model's node builds them with makeAnimMats (slot 33) from the
 * copy's root transform (record +0x10) into the shared AnimMats buffer (+0x38).
 *
 * @param item  the instance record to draw (On Tour tInstanceRecord* inst)
 * @return the animation matrices, or 0 when the model instance has none
 */
const t4Matrix* cMultiSplineModifier::getAnimMats(tInstanceRecord* item)
{
    tInstanceRecord* cur = Instance;
    if (((void*)item) == ((void*)cur)) {
        cInstanceNode* obj = item->m_pActiveNode;
        if (obj->hasAnimMats()) {
            obj = Instance->m_pActiveNode;
            return obj->getAnimMats();
        }
        return 0;
    }
    cInstanceNode* obj = cur->m_pActiveNode;
    obj->makeAnimMats((const t4Matrix*)&item->m_fmTransform, AnimMats);
    return AnimMats;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_postUpdate);
#ifdef SKIP_ASM
/**
 * Lets the model instance's node refresh its root transform after the update.
 *
 * Calls updateRootTransform (slot 51) on the model instance's node (+0x40, node at +0xC), the cMoveNode that owns
 * this modifier's block.
 */
void cMultiSplineModifier::postUpdate()
{
    // The model's node owns the modifier block this modifier sits in (cMoveNode::ModifierBlock): it is a cMoveNode.
    cMoveNode* node = static_cast<cMoveNode*>(Instance->m_pActiveNode);
    node->updateRootTransform();
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_updateNodes);
#ifdef SKIP_ASM
struct sSmMat_AC20 {
    t4Vector r[4];
    sSmMat_AC20() {}
    void setAxisRot(const t4Vector& axis, float angle);
    void setCols(const float& a00, const float& a10, const float& a20, const float& a30,
                 const float& a01, const float& a11, const float& a21, const float& a31,
                 const float& a02, const float& a12, const float& a22, const float& a32,
                 const float& a03, const float& a13, const float& a23, const float& a33);
    sSmMat_AC20(const sSmMat_AC20& o)
    {
        Mat4CopyVolatile(this, &o);
    }
    sSmMat_AC20& operator=(const sSmMat_AC20& o)
    {
        Mat4CopyVolatile(this, &o);
        return *this;
    }
} __attribute__((aligned(16)));


// PORT: PS2-only VU0 inline asm (4x4 matrix * matrix).
static inline sSmMat_AC20 mulMat_AC20(const sSmMat_AC20& a, const sSmMat_AC20& b)
{
#if EE_INLINE_ASM
    sSmMat_AC20 r;
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(&r), "r"(&a), "r"(&b)
        : "memory");
    return r;
#else
    sSmMat_AC20 r;
    sSmMat_AC20 result;
    for (int i = 0; i < 4; i++) {
        result.r[i].x = a.r[0].x * b.r[i].x + a.r[1].x * b.r[i].y + a.r[2].x * b.r[i].z + a.r[3].x * b.r[i].w;
        result.r[i].y = a.r[0].y * b.r[i].x + a.r[1].y * b.r[i].y + a.r[2].y * b.r[i].z + a.r[3].y * b.r[i].w;
        result.r[i].z = a.r[0].z * b.r[i].x + a.r[1].z * b.r[i].y + a.r[2].z * b.r[i].z + a.r[3].z * b.r[i].w;
        result.r[i].w = a.r[0].w * b.r[i].x + a.r[1].w * b.r[i].y + a.r[2].w * b.r[i].z + a.r[3].w * b.r[i].w;
    }
    r = result;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float atan2_AC20(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (0.0f <= y)
            return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f) {
        if (0.0f < y)
            r += 3.1415927f;
        else
            r -= 3.1415927f;
    }
    return r;
}

// Fills the matrix column by column.
inline void sSmMat_AC20::setCols(const float& a00, const float& a10, const float& a20, const float& a30,
                                 const float& a01, const float& a11, const float& a21, const float& a31,
                                 const float& a02, const float& a12, const float& a22, const float& a32,
                                 const float& a03, const float& a13, const float& a23, const float& a33)
{
    r[0].x = a00;
    r[1].x = a10;
    r[2].x = a20;
    r[3].x = a30;
    r[0].y = a01;
    r[1].y = a11;
    r[2].y = a21;
    r[3].y = a31;
    r[0].z = a02;
    r[1].z = a12;
    r[2].z = a22;
    r[3].z = a32;
    r[0].w = a03;
    r[1].w = a13;
    r[2].w = a23;
    r[3].w = a33;
}

inline void sSmMat_AC20::setAxisRot(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle);
    float t = 1.0f - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    setCols(tx * x + c, tx * y + sz, tx * z - sy, 0.0f,
            ty * x - sz, ty * y + c, ty * z + sx, 0.0f,
            tz * x + sy, tz * y - sx, tz * z + c, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f);
}




struct sSplineInst_AC20 {
    char pad_0x0[0x10];
    sSmMat_AC20 mat;        // 0x10
};


/**
 * Places every instance copy along the spline: evaluates it at evenly spaced distances and writes each copy's
 * root transform.
 *
 * Distances start at OffsetDistance (+0x10), step by Length / NumModels and wrap into [0, Length). Each Nodes
 * entry (+0x3C) gets the spline's position, direction and DDir plus Dir.x^2 and Dir.y^2. OrientType (+0x8) 2
 * or 3 adds yaw and 1 or 3 pitch; with the position this forms the copy's record matrix (+0x10), turned by
 * HeadTweak (+0xC) about the up axis when nonzero. Clears RootTransformDirty (+0x30).
 *
 * @return no meaningful value (the C body has no return statement; On Tour's updateNodes returns void)
 */
void* cMultiSplineModifier::updateNodes()
{
    cMultiSplineModifier* self = this;
    float offsets[256];
    sSmMat_AC20 rot;
    t4Vector ang;
    int i;
    float step = self->Spline.Length / (float)self->NumModels;
    offsets[0] = self->OffsetDistance;
    for (int k = 1; k < self->NumModels; k++) {
        offsets[k] = offsets[k - 1] + step;
    }
    cMultiSplineModifier* sub = (cMultiSplineModifier*)((char*)&self->NumModels);
    for (int k = 0; k < self->NumModels; k++) {
        if (offsets[k] < 0.0f) {
            offsets[k] = offsets[k] + self->Spline.Length;
        } else if (offsets[k] >= self->Spline.Length) {
            offsets[k] = offsets[k] - self->Spline.Length;
        }
    }
    if (self->HeadTweak != 0.0f) {
        rot.setAxisRot(t4vect_ZAxis, *(float*)&sub->OrientType);
    }
    tMultiNode* pt = self->Nodes;
    for (i = 0; i < self->NumModels; i++, pt++) {
        float rx = 0.0f;
        float ry = rx;
        float rz = rx;
        self->Spline.getPos(offsets[i], pt->Pos, pt->Dir, pt->DDir);
        pt->X2 = pt->Dir.x * pt->Dir.x;
        pt->Y2 = pt->Dir.y * pt->Dir.y;
        if (self->OrientType == kSplineOrient_Heading || self->OrientType == kSplineOrient_HeadingPitch) {
            rz -= atan2_AC20(pt->Dir.y, pt->Dir.x);
        }
        if (self->OrientType == kSplineOrient_Pitch || self->OrientType == kSplineOrient_HeadingPitch) {
            ry += atan2_AC20(pt->Dir.z, SqrtF(pt->X2 + pt->Y2));
        }
        ang.x = rx;
        ang.y = ry;
        ang.z = rz;
        sSplineInst_AC20* node = ((sSplineInst_AC20*)self->NodeInst[i]);
        float sx, cx, sy, cy, sz, cz;
        fSinCos(&sx, &cx, ang.x);
        sSmMat_AC20* nodeMat = &node->mat;
        fSinCos(&sy, &cy, ang.y);
        fSinCos(&sz, &cz, ang.z);
        float sxsy = sx * sy;
        float cxsz = cx * sz;
        node->mat.r[0].x = cy * cz;
        node->mat.r[0].y = -cy * sz;
        node->mat.r[0].z = sy;
        node->mat.r[0].w = 0.0f;
        node->mat.r[1].x = sxsy * cz + cxsz;
        node->mat.r[1].y = cx * cz - sxsy * sz;
        node->mat.r[1].z = -sx * cy;
        node->mat.r[1].w = 0.0f;
        node->mat.r[2].x = sx * sz - cx * sy * cz;
        node->mat.r[2].y = cxsz * sy + sx * cz;
        node->mat.r[2].z = cx * cy;
        node->mat.r[2].w = 0.0f;
        node->mat.r[3].x = pt->Pos.x;
        node->mat.r[3].y = pt->Pos.y;
        node->mat.r[3].z = pt->Pos.z;
        node->mat.r[3].w = 1.0f;
        if (self->HeadTweak != 0.0f) {
            *nodeMat = mulMat_AC20(*nodeMat, rot);
        }
    }
    self->RootTransformDirty = 0;
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds a loop leftover)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_updateIntersectInfo);
#ifdef SKIP_ASM
/**
 * Adds a car's motion to an intersect info: the velocity at the hit point and the angular velocity.
 *
 * Finds the car the hit instance belongs to (NodeInst) and does nothing when there is none. The rest is
 * cSplineModifier::updateIntersectInfo with the car's tMultiNode: the linear part is the normalised Dir times Velocity;
 * the angular rate (from Dir, DDir, X2 and Y2, left 0 when |Dir.x| <= 1e-5) is scaled by Velocity and turned into world
 * space by the car's instance transform. Ivel gets the linear part plus (Ipos - Pos) x angvel, Iangvel gets angvel.
 *
 * @param intInfo  the intersect info to update (Inst: the instance hit; Ipos; Ivel and Iangvel are added to)
 */
void cMultiSplineModifier::updateIntersectInfo(tIntersectInfo& intInfo)
{
    int nodeNum;
    // NOTE: the search returns when it runs out, and the count is tested again after it, as retail's branches show (the
    // state pointer is set between the two tests).
    for (nodeNum = 0;; nodeNum++) {
        if (nodeNum >= NumModels) {
            return;
        }
        if (NodeInst[nodeNum] == intInfo.Inst) {
            break;
        }
    }
    cMultiSplineModifierState* state = (cMultiSplineModifierState*)&NumModels; // the state part (+0x4)
    if (nodeNum < NumModels) {
        tMultiNode* node = &Nodes[nodeNum];
        float dhdl = 0.0f;
        float dpdl = dhdl;
        float dirX = node->Dir.x;
        if (0.00001f < AbsF(dirX)) {
            float ddirY = node->DDir.y;
            float ddirX = node->DDir.x;
            float x2 = node->X2;
            float sum = x2 + node->Y2;
            dpdl = -x2 / sum;
            dpdl *= ddirY / dirX - node->Dir.y * ddirX / x2;
            dhdl = (1.0f / SqrtF(sum)) * (node->DDir.z - node->Dir.z * (ddirX + ddirY) / sum);
        }
        t4Vector vel = Vec4Scale(Vec4Normalize(node->Dir), state->Velocity);
        t4Vector angvel;
        angvel.x = 0.0f;
        angvel.z = dpdl * Velocity;
        angvel.y = dhdl * Velocity;
        angvel.w = 0.0f;
        angvel = Mat4MulVec((const t4Matrix*)&NodeInst[nodeNum]->m_fmTransform, angvel);
        t4Vector r = Vec4Sub(intInfo.Ipos, node->Pos);
        Vec4AddInPlace(intInfo.Ivel, Vec4Add(vel, Vec3Cross(r, angvel)));
        Vec4AddInPlace(intInfo.Iangvel, angvel);
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_render);
#ifdef SKIP_ASM
/**
 * Draws every instance copy but the first that passes the view test, then the spline path when DrawPath is
 * set.
 *
 * Refreshes the transforms first when dirty (slot 3). Each copy's box (Nodes +0x3C, at +0x30) goes through the graphics
 * manager's ClipBoundBox (slot 93, with GetNetMatrix's matrix): GM_CLIPCODE_OUTSIDE (culled) is skipped; otherwise the
 * model's node builds the copy's matrices (makeAnimMats, slot 33, into AnimMats +0x38) and draws them (slot 5) with
 * flags 0x420 when the box needs clipping (GM_CLIPCODE_CROSSING) or 0x400 when inside (GM_CLIPCODE_INSIDE). DrawPath
 * (+0x1C) draws the spline in Colour (+0x20) through cSpline_draw.
 */
void cMultiSplineModifier::render()
{
    if (RootTransformDirty != 0) {
        sVEntry<void(void*)>* vt = (sVEntry<void(void*)>*)VPTR_AT(this, 0);
        updateRootTransform();
    }
    cInstanceNode* model = Instance->m_pActiveNode;
    cPS2GraphicsMan* w = cGraphicsMan_TheGraphicsMan;
    for (int i = 1; i < NumModels; i++) {
        tMultiNode* box = &Nodes[i];
        int hit = w->ClipBoundBox(box->BoundBox.MinPoint, box->BoundBox.MaxPoint, w->GetNetMatrix());
        if (hit != GM_CLIPCODE_OUTSIDE) {
            model->makeAnimMats((const t4Matrix*)&NodeInst[i]->m_fmTransform, AnimMats);
            if (hit != GM_CLIPCODE_INSIDE) {
                model->renderModel(AnimMats, 1056);
            } else {
                model->renderModel(AnimMats, 0x400);
            }
        }
    }
    if (DrawPath != 0) {
        Spline.draw(Colour);
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a multi-spline modifier to a replay frame: its state, spline, model instance and each copy's id.
 *
 * Writes the 0x34-byte state (+0x4), the spline (+0x48), the model instance through the frame's
 * writeReplayInstance (slot 5) and, per copy, the word at +0x78 of its record, which the replay constructor
 * reads back as the id to allocate.
 *
 * @param stream  replay frame to write to (On Tour cBxReplayFrame*)
 */
void cMultiSplineModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)&NumModels, 52);
    Spline.writeToReplayFrame(stream);
    stream->writeReplayInstance((const tInstanceRecord*)Instance);
    for (int i = 0; i < NumModels; i++) {
        stream->write((const char*)&NodeInst[i]->m_RID, 4);
    }
}
#endif
