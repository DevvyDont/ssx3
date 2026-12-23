#include "vtable.h"
#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/rider.h"
#include "object/movenode.h"
#include "world/worldrecords.h"
#include "object/instancenode.h"
#include "object/instanceman.h"
#include "world/instancerecord.h"
#include "intersect/bxnash.h"
#include "ui/uithing.h"
#include "world/worldview.h"
#include "object/spline3d.h"
#include "object/splinemodifier.h"
#include "object/raillink.h"
#include "object/multisplinemodifier.h"
#include "object/railmodifier.h"
#include "render/ps2graphicsman.h"
#include "replay/bxreplayframe.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_cSplineModifier);
#ifdef SKIP_ASM
extern t4Vector t4vect_Zero;
extern "C" void cSpline_readFromReplayFrame(cSpline* self, cBxReplayFrame* stream);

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
    cSpline_readFromReplayFrame(follower, stream);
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
    Velocity = speed * 27.77777862548828f;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cSplineModifier_update);
#ifdef SKIP_ASM
extern "C" float cObjectInterface_getUpdateTime();

struct cSplineModifier_9698 {
    char pad_0x0[0x30];
    int mode;               // 0x30
    char pad_0x34[0x8];
    float pos;              // 0x3C
    float accel;            // 0x40
    float accelTime;        // 0x44
    float speed;            // 0x48
    int field_0x4c;
    int stopped;            // 0x50
    int active;             // 0x54
    int dirty;              // 0x58
    char pad_0x5c[0x88];
    float length;           // 0xE4
};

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
            OffsetDistance = Spline.Length - 0.10000000149011612f;
        } else if (mode == kSplineSeq_PingPong) {
            Velocity = -Velocity;
            OffsetDistance = pos - (pos - (Spline.Length - 0.10000000149011612f));
        } else if (mode == 4) {
            Start = 0;
            Complete = true;
            Velocity = -Velocity;
            OffsetDistance = Spline.Length - 0.10000000149011612f;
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

extern "C" float func_0031C228(float);
extern "C" void fSinCos(float* s, float* c, float angle);
extern "C" void cSpline_getPos(void* follow, float t, void* pos, void* vel, void* acc);





extern t3Vector t4vect_ZAxis;


static inline float Atan2_9830(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707963705062866f;
        return -1.5707963705062866f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            a += 3.1415927410125732f;
        else
            a -= 3.1415927410125732f;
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
    cSpline_getPos(((char*)&Spline), OffsetDistance, &Pos, &Dir, &DDir);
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
        const t3Vector* axis = &t4vect_ZAxis;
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
    if (9.999999747378752e-06f < AbsF(dirX)) {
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
extern "C" void cSpline_writeToReplayFrame(cSpline* self, cBxReplayFrame* stream);

/**
 * Writes a spline modifier to a replay frame: its 0x50-byte state (+0x10), then its spline (+0xD8).
 *
 * @param stream  replay frame to write to (On Tour cBxReplayFrame*)
 */
void cSplineModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((char*)&BoundBox, 80);
    cSpline_writeToReplayFrame(&Spline, stream);
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_cMultiSplineModifier);
#ifdef SKIP_ASM
// tARGB with a 4-float constructor.
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};
extern "C" void cSpline_init(void* ref, int id);
extern "C" void cMultiSplineModifier_setSpeed(cMultiSplineModifier* self, float v);
extern "C" void cMultiSplineModifier_allocInstances(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_allocNodes(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_setupNodes(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_setupOverlapSystem(cMultiSplineModifier* self);
extern "C" void* cMultiSplineModifier_updateNodes(cMultiSplineModifier* self);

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
cMultiSplineModifier::cMultiSplineModifier(tAddMultiSplineData* desc, tInstanceRecord* model)
{
    Instance = (tInstanceRecord*)model;
    Spline.SplineId = 0xFFFFFFFF;
    Spline.Seg = 0;
    Spline.SegIndex = 0;
    Spline.Length = 0.0f;
    Radius = 0.0f;
    NumModels = desc->NumModels;
    OrientType = desc->Orient;
    HeadTweak = desc->Heading * 0.01745329424738884f;
    cSpline_init(&Spline, (int)desc->SplineId);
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
extern "C" void cMultiSplineModifier_allocNodes(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_setupNodes(cMultiSplineModifier* self);
extern "C" void cMultiSplineModifier_setupOverlapSystem(cMultiSplineModifier* self);
cInstanceMan* cObjectInterface_getInstanceMan();
extern "C" tInstanceRecord* cInstanceMan_allocInstance(void* man, unsigned int id);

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
    cSpline_readFromReplayFrame(follower, stream);
    Instance = stream->readReplayInstance();
    allocNodes();
    unsigned int id = 0xFFFFFFFF;
    for (int i = 0; i < NumModels; i++) {
        stream->read((char*)&id, 4);
        NodeInst[i] = cInstanceMan_allocInstance(cObjectInterface_getInstanceMan(), id);
    }
    setupNodes();
    setupOverlapSystem();
    RootTransformDirty = 1;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", _$_20cMultiSplineModifier);
#ifdef SKIP_ASM
void cMemMan_free(void*);
cInstanceMan* cObjectInterface_getInstanceMan();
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
extern char str_MultiAnimMats[];
extern char str_MultiNodes[];
extern char str_NodeInsts[];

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
    *pn = new (str_MultiAnimMats, 0x20000000, 0) tAnimMat[self->Instance->m_Model->m_iNumMeshes];
    tMultiNode** ps = &self->Nodes;
    *ps = new (str_MultiNodes, 0xA0000000, 0) tMultiNodeElem[self->NumModels];
    self->NodeInst = new (str_NodeInsts, 0x20000000, 0) tInstanceRecord*[self->NumModels];
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_allocInstances);
#ifdef SKIP_ASM
cInstanceMan* cObjectInterface_getInstanceMan();
extern "C" void* cInstanceMan_allocInstance1(void* man);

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
cInstanceMan* cObjectInterface_getInstanceMan();
extern "C" void MEM_copy(void* dst, void* src, int n);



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
    Velocity = speed * 27.77777862548828f;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_update);
#ifdef SKIP_ASM
extern "C" float cObjectInterface_getUpdateTime();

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
    ((cMultiSplineModifier*)this)->updateNodes();
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cMultiSplineModifier_setupOverlapSystem);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "replay/bxreplayframe.h"
#include "object/transformmodifier.h"

// An axis-aligned bounding box (min and max corners).
struct sBoundBox { t4Vector min, max; };


// An octree hash-cell key: depth level and integer cell coordinates.
struct sSmCell { int level; int x, y, z; };

extern "C" void nash_Nash_findkey(void* out, const void* box);

extern "C" void nash_Octant_addnode(void* root, int idx, void* item, const void* target);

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


extern "C" void cInstanceNode_getBoundBoxInfo(void* self, void* box, float* radius);
extern "C" void* cObjectInterface_getNash();

static inline t4Vector instPos_A5F8(cMultiSplineModifier* self, int i)
{
    return ((sSmInst_A5F8*)self->NodeInst[i])->pos;
}


static inline void insert_A5F8(char* w, void* item, const void* box)
{
    sSmCell c;
    nash_Nash_findkey(&c, box);
    nash_Octant_addnode(findRoot(w, c.x, c.y, c.z), 0, item, &c);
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
    cInstanceNode_getBoundBoxInfo((char*)self->Instance->m_pActiveNode, bound, &(*(sSub_A5F8*)&self->NumModels).radius);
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
void operator_delete(int*);
extern "C" void* cObjectInterface_getNash();


extern "C" void nash_Nash_findkey_A780(nash_CellKey* out, void* box) __asm__("nash_Nash_findkey");
extern "C" void nash_Cell_remnode_A780(nash_Cell* oct, int type, void* node, nash_CellKey* key,
                                   nash_Octant* cell) __asm__("nash_Cell_remnode");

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
        nash_Cell_remnode_A780(octant->rootcell, 0, node, &key, octant);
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





extern "C" void* cObjectInterface_getNash();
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

extern t4Vector t4vect_ZAxis_AC20 __asm__("t4vect_ZAxis");
extern "C" float func_0031C228(float);
extern "C" void fSinCos(float* s, float* c, float angle);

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
            return 1.5707963705062866f;
        return -1.5707963705062866f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f) {
        if (0.0f < y)
            r += 3.1415927410125732f;
        else
            r -= 3.1415927410125732f;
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
        rot.setAxisRot(t4vect_ZAxis_AC20, *(float*)&sub->OrientType);
    }
    tMultiNode* pt = self->Nodes;
    for (i = 0; i < self->NumModels; i++, pt++) {
        float rx = 0.0f;
        float ry = rx;
        float rz = rx;
        cSpline_getPos((char*)&self->Spline, offsets[i], &pt->Pos, &pt->Dir, &pt->DDir);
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
        if (9.999999747378752e-06f < AbsF(dirX)) {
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


// The graphics-manager slot render calls by hand: 93 ClipBoundBox (its argument is a call).
typedef sVEntry<int(void*, t4Vector*, t4Vector*, const t4Matrix&)> tClipBoundBoxSlot;


extern "C" void cSpline_draw(void* a, void* b);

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
#if RETAIL_VTABLES
        tClipBoundBoxSlot* vt = (tClipBoundBoxSlot*)VPTR_OF(cGraphicsMan, w);
        void* thisp = vthis(w, vt[93]);
        tMultiNode* box = &Nodes[i];
        int hit = vt[93].fn(thisp, &box->BoundBox.MinPoint, &box->BoundBox.MaxPoint, w->GetNetMatrix());
#else
        tMultiNode* box = &Nodes[i];
        int hit = w->ClipBoundBox(box->BoundBox.MinPoint, box->BoundBox.MaxPoint, w->GetNetMatrix());
#endif /* RETAIL_VTABLES */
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
        cSpline_draw(&Spline, &Colour);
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
    cSpline_writeToReplayFrame(&Spline, stream);
    stream->writeReplayInstance((const tInstanceRecord*)Instance);
    for (int i = 0; i < NumModels; i++) {
        stream->write((const char*)&NodeInst[i]->m_RID, 4);
    }
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cRailLink_add);
#ifdef SKIP_ASM
/**
 * Links a rail link into the list right after this one.
 *
 * Sets node->Prev to this and node->Next to this->Next (whose Prev becomes @p node), then this->Next to @p
 * node; called on a list head, it adds at the front.
 *
 * @param node  the link to insert (On Tour cRailLink* effect)
 */
void cRailLink::add(cRailLink* node)
{
    cRailLink* head = Next;
    if (head != 0) {
        head->Prev = node;
    }
    node->Prev = this;
    node->Next = Next;
    Next = node;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cRailLink_append);
#ifdef SKIP_ASM
/**
 * Appends a rail link to the end of the chain this link belongs to.
 *
 * Follows the Next links from this link to the last node and attaches @p other after it, clearing other->Next.
 *
 * @param other  link to append
 */
void cRailLink::append(cRailLink* other)
{
    cRailLink* link = this;
    while (link->Next != 0) {
        link = link->Next;
    }
    other->Next = 0;
    other->Prev = link;
    link->Next = other;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cRailLink_unlink);
#ifdef SKIP_ASM
/**
 * Removes this link from its rail list.
 *
 * Points the next link's Prev at this link's Prev and the previous link's Next at this link's Next (each only when
 * present), then clears both of this link's pointers. The twin of cEffectLink_unlink for effect links.
 */
void cRailLink::unlink()
{
    if (Next != 0) {
        Next->Prev = Prev;
    }
    if (Prev != 0) {
        Prev->Next = Next;
    }
    Next = 0;
    Prev = 0;
}
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cRailModifier_cRailModifier);
#ifdef SKIP_ASM
void operator_delete(int*);
extern "C" void* cObjectInterface_getNash();
extern "C" void* cObjectInterface_getWorld();
extern "C" void nash_Nash_findkey(void* out, const void* box);
extern "C" void nash_Cell_remnode(void* node, int idx, void* item, const void* target, const void* cur);
extern "C" void nash_Octant_addnode(void* root, int idx, void* item, const void* target);
extern char cRailModifier_vtbl[];
extern "C" void cRailModifier_buildXform(void* self);
struct sSmMod_C040;
extern "C" void cRailModifier_updateBoundBox(cRailModifier* self);

struct sSmCell_B708 {
    int level;
    int x, y, z;
};
struct sSmNode_B708 {
    sSmNode_B708* child[2][2][2];   // 0x00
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
struct sSmRoot_B708 {
    sSmCell_B708 cell;              // 0x00
    sSmNode_B708* node;             // 0x10
};
static inline sSmRoot_B708* findRoot_B708(char* w, int x, int y, int z)
{
    sSmRoot_B708* r = (sSmRoot_B708*)w;
    sSmRoot_B708* rx = x >= 0 ? r : r + 4;
    sSmRoot_B708* ry = y >= 0 ? rx : rx + 2;
    sSmRoot_B708* rz = z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_B708(char* w, void* item, const tBoundBox* box)
{
    (*(int*)(w + 0xA0))++;
    sSmCell_B708 c;
    nash_Nash_findkey(&c, box);
    sSmRoot_B708* r = findRoot_B708(w, c.x, c.y, c.z);
    nash_Cell_remnode(r->node, 2, item, &c, &r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_B708(char* w, void* item, const tBoundBox* box)
{
    sSmCell_B708 c;
    nash_Nash_findkey(&c, box);
    nash_Octant_addnode(findRoot_B708(w, c.x, c.y, c.z), 2, item, &c);
}

static inline tSplineRecord* toTrack_B708(unsigned int p)
{
    return (tSplineRecord*)(p << 2);
}

static inline tSplineRecord* refToTrack_B708(WC_TAG_ARG v)
{
    unsigned int p = WC_TAG_LOC(v);
    if (p == 0) {
        return 0;
    }
    return toTrack_B708(p);
}

// The spline record a resource id names (world cache type 8), or 0 when its section is not loaded.
static inline tSplineRecord* splineRecord_B708(const unsigned int& id)
{
    cWorld* world = (cWorld*)cObjectInterface_getWorld();
    cWorldCacheTable* table = world->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (table == 0) {
        return 0;
    }
    return refToTrack_B708(*(unsigned int*)&table->m_pCacheTable[8].m_pDataTag[id >> 8]);
}

static inline tBoundBox getBox_B708(const tInstanceRecord* m)
{
    tBoundBox b;
    (*(&b.MinPoint)).x = m->m_fvMin.m[0];
    (*(&b.MinPoint)).y = m->m_fvMin.m[1];
    (*(&b.MinPoint)).z = m->m_fvMin.m[2];
    (*(&b.MinPoint)).w = 1.0f;
    (*(&b.MaxPoint)).x = m->m_fvMax.m[0];
    (*(&b.MaxPoint)).y = m->m_fvMax.m[1];
    (*(&b.MaxPoint)).z = m->m_fvMax.m[2];
    (*(&b.MaxPoint)).w = 1.0f;
    return b;
}

static inline void setBox_B708(char* self, tBoundBox b)
{
    *(tBoundBox*)(self + 0x10) = b;
}

static inline void grow_B708(tBoundBox& box, float d)
{
    t4Vector pad;
    pad.x = d;
    pad.y = d;
    pad.z = d;
    pad.w = 0.0f;
    Vec4SubInPlaceNoClobber(*(&box.MinPoint), pad);
    Vec4AddInPlaceNoClobber(*(&box.MaxPoint), pad);
}

#if RETAIL_VTABLES
/**
 * Builds a rail modifier for an instance's rail spline and puts it in the Nash rail-space octree in place of
 * the spline's segments.
 *
 * Takes SplineId and Mesh from @p desc. When the instance's node has no bound box (slot 44, hasBoundBox),
 * BoundBox is the record's box (+0x60 to +0x74) grown by 100. cRailModifier_buildXform() makes the transform
 * and space node, cRailModifier_updateBoundBox() refreshes the box and Node is inserted into octree list 2,
 * from which every segment of the spline is then removed.
 *
 * @param desc   the rail data (On Tour const tAddRailData&: SplineId +0x4, Mesh +0x8)
 * @param model  the instance the rail belongs to (On Tour tInstanceRecord* inst)
 * @return @p self
 */
extern "C" char* cRailModifier_cRailModifier(cRailModifier* self, tAddRailData* desc, tInstanceRecord* model)
{
    tBoundBox* box = ((&self->BoundBox));
    self->SplineId = 0xFFFFFFFF;
    VPTR_OF(cRailLink, self) = (void**)cRailModifier_vtbl;
    self->Next = 0;
    self->Prev = 0;
    self->Instance = (tInstanceRecord*)model;
    self->SplineId = desc->SplineId;
    self->Mesh = desc->Mesh;
    cInstanceNode* modelObj = model->m_pActiveNode;
    if (modelObj->hasBoundBox() == 0) {
        tInstanceRecord* instModel = self->Instance;
        tBoundBox bounds;
        (*(&bounds.MinPoint)).x = instModel->m_fvMin.m[0];
        (*(&bounds.MinPoint)).y = instModel->m_fvMin.m[1];
        (*(&bounds.MinPoint)).z = instModel->m_fvMin.m[2];
        (*(&bounds.MinPoint)).w = 1.0f;
        (*(&bounds.MaxPoint)).x = instModel->m_fvMax.m[0];
        (*(&bounds.MaxPoint)).y = instModel->m_fvMax.m[1];
        (*(&bounds.MaxPoint)).z = instModel->m_fvMax.m[2];
        (*(&bounds.MaxPoint)).w = 1.0f;
        setBox_B708(((char*)self), bounds);
        t4Vector margin;
        margin.x = 100.0f;
        margin.y = 100.0f;
        margin.z = 100.0f;
        margin.w = 0.0f;
        Vec4SubInPlaceNoClobber((*(&(((&self->BoundBox)))->MinPoint)), margin);
        Vec4AddInPlaceNoClobber((*(&(((&self->BoundBox)))->MaxPoint)), margin);
    }
    cRailModifier_buildXform(((char*)self));
    self->updateBoundBox();
    insert_B708((char*)cObjectInterface_getNash(), self->Node, box);
    tSplineRecord* track = splineRecord_B708(self->SplineId);
    tSplineSegmentRecord* seg = track->m_HeaderSeg;
    for (int i = 0; i < track->m_iNumSegments; i++) {
        tBoundBox bounds;
        (*(&bounds.MinPoint)).x = seg->m_fvMin.m[0];
        (*(&bounds.MinPoint)).y = seg->m_fvMin.m[1];
        (*(&bounds.MinPoint)).z = seg->m_fvMin.m[2];
        (*(&bounds.MinPoint)).w = 1.0f;
        (*(&bounds.MaxPoint)).x = seg->m_fvMax.m[0];
        (*(&bounds.MaxPoint)).y = seg->m_fvMax.m[1];
        (*(&bounds.MaxPoint)).z = seg->m_fvMax.m[2];
        (*(&bounds.MaxPoint)).w = 1.0f;
        remove_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
    return ((char*)self);
}
#else
/**
 * Builds a rail modifier for an instance's rail spline and puts it in the Nash rail-space octree in place of
 * the spline's segments.
 *
 * Takes SplineId and Mesh from @p desc. When the instance's node has no bound box (hasBoundBox), BoundBox is the
 * record's box grown by 100. buildXform() makes the transform and space node, updateBoundBox() refreshes the box and
 * Node is inserted into octree list 2, from which every segment of the spline is then removed.
 *
 * @param desc   the rail data (On Tour const tAddRailData&)
 * @param model  the instance the rail belongs to (On Tour tInstanceRecord* inst)
 */
cRailModifier::cRailModifier(tAddRailData* desc, tInstanceRecord* model)
{
    SplineId = 0xFFFFFFFF;
    Next = 0;
    Prev = 0;
    Instance = model;
    SplineId = desc->SplineId;
    Mesh = desc->Mesh;
    cInstanceNode* modelObj = model->m_pActiveNode;
    if (modelObj->hasBoundBox() == 0) {
        BoundBox = getBox_B708(Instance);
        t4Vector margin;
        margin.x = 100.0f;
        margin.y = 100.0f;
        margin.z = 100.0f;
        margin.w = 0.0f;
        Vec4SubInPlaceNoClobber(BoundBox.MinPoint, margin);
        Vec4AddInPlaceNoClobber(BoundBox.MaxPoint, margin);
    }
    buildXform();
    updateBoundBox();
    insert_B708((char*)cObjectInterface_getNash(), Node, &BoundBox);
    tSplineRecord* track = splineRecord_B708(SplineId);
    tSplineSegmentRecord* seg = track->m_HeaderSeg;
    for (int i = 0; i < track->m_iNumSegments; i++) {
        tBoundBox bounds;
        bounds.MinPoint.x = seg->m_fvMin.m[0];
        bounds.MinPoint.y = seg->m_fvMin.m[1];
        bounds.MinPoint.z = seg->m_fvMin.m[2];
        bounds.MinPoint.w = 1.0f;
        bounds.MaxPoint.x = seg->m_fvMax.m[0];
        bounds.MaxPoint.y = seg->m_fvMax.m[1];
        bounds.MaxPoint.z = seg->m_fvMax.m[2];
        bounds.MaxPoint.w = 1.0f;
        remove_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (cMoveNode's add-rail path).
 *
 * @param self  memory for the modifier
 * @param desc  the rail data
 * @param model  the instance the rail belongs to
 * @return the rail modifier (@p self)
 */
extern "C" char* cRailModifier_cRailModifier(cRailModifier* self, tAddRailData* desc, tInstanceRecord* model)
{
    return (char*)new (self) cRailModifier(desc, model);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/splinemodifier", cRailModifier_cRailModifier1);
#ifdef SKIP_ASM
void operator_delete(int*);
extern "C" void* cObjectInterface_getNash();

struct sSmBox_BA88 {
    t4Vector min;
    t4Vector max;
};
struct sSmCell_BA88 {
    int level;
    int x, y, z;
};
struct sSmNode_BA88 {
    sSmNode_BA88* child[2][2][2];   // 0x00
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
struct sSmRoot_BA88 {
    sSmCell_BA88 cell;              // 0x00
    sSmNode_BA88* node;             // 0x10
};
struct sSmSeg_BA88 {
    char pad0[0x64];
    sSmSeg_BA88* next;              // 0x64
    char pad68[4];
    float minx, miny, minz;         // 0x6C
    float maxx, maxy, maxz;         // 0x78
};
struct sSmTrack_BA88 {
    char pad0[0x20];
    int count;                      // 0x20
    sSmSeg_BA88* first;             // 0x24
};
struct sSmSet_BA88 {
    char pad0[0x44];
    unsigned int* refs;             // 0x44
};
struct sSmWorld_BA88 {
    char pad0[0x8];
    sSmSet_BA88** sets;             // 0x8
};

extern "C" void* cObjectInterface_getWorld();
extern "C" void nash_Nash_findkey(void* out, const void* box);
extern "C" void nash_Cell_remnode(void* node, int idx, void* item, const void* target, const void* cur);
extern "C" void nash_Octant_addnode(void* root, int idx, void* item, const void* target);
extern char cRailModifier_vtbl[];
extern "C" void cRailModifier_buildXform(void* self);

static inline sSmRoot_BA88* findRoot_BA88(char* w, const sSmCell_BA88& c)
{
    sSmRoot_BA88* r = (sSmRoot_BA88*)w;
    sSmRoot_BA88* rx = c.x >= 0 ? r : r + 4;
    sSmRoot_BA88* ry = c.y >= 0 ? rx : rx + 2;
    sSmRoot_BA88* rz = c.z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_BA88(char* w, void* item, const sSmBox_BA88* box)
{
    (*(int*)(w + 0xA0))++;
    sSmCell_BA88 c;
    nash_Nash_findkey(&c, box);
    sSmRoot_BA88* r = findRoot_BA88(w, c);
    nash_Cell_remnode(r->node, 2, item, &c, &r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_BA88(char* w, void* item, const sSmBox_BA88* box)
{
    sSmCell_BA88 c;
    nash_Nash_findkey(&c, box);
    nash_Octant_addnode(findRoot_BA88(w, c), 2, item, &c);
}

static inline sSmTrack_BA88* toTrack_BA88(unsigned int p)
{
    return (sSmTrack_BA88*)(p << 2);
}

static inline sSmTrack_BA88* refToTrack_BA88(WC_TAG_ARG v)
{
    unsigned int p = WC_TAG_LOC(v);
    if (p == 0) {
        return 0;
    }
    return toTrack_BA88(p);
}

struct sSmRef_BA88 {
    unsigned int id;

    sSmTrack_BA88* get()
    {
        sSmSet_BA88* set = (*(sSmWorld_BA88**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return refToTrack_BA88(set->refs[id >> 8]);
    }
};

/**
 * Rebuilds a rail modifier from a replay frame and puts it back in the Nash rail-space octree in place of its
 * spline's segments.
 *
 * Reads the 0x30-byte state (BoundBox, SplineId, Mesh at +0x10) and the instance (readReplayInstance),
 * rebuilds the transform and space node with cRailModifier_buildXform(), inserts Node under the stored
 * BoundBox (octree list 2) and removes the spline's segments from that list. The box is not recomputed.
 *
 * @param src  replay frame to read from (On Tour cBxReplayFrame*)
 * @return @p self
 */
char* cRailModifier::cRailModifier1(cBxReplayFrame* src)
{
#if RETAIL_VTABLES
    SplineId = 0xFFFFFFFF;
    VPTR_OF(cRailLink, this) = (void**)cRailModifier_vtbl;
    Next = 0;
    Prev = 0;
    src->read((char*)&BoundBox, 0x30);
    Instance = src->readReplayInstance();
    cRailModifier_buildXform(((char*)this));
    insert_BA88((char*)cObjectInterface_getNash(), Node, (sSmBox_BA88*)(&BoundBox));
    sSmTrack_BA88* track = ((sSmRef_BA88*)(&SplineId))->get();
    sSmSeg_BA88* seg = track->first;
    for (int i = 0; i < track->count; i++) {
        sSmBox_BA88 segBox;
        segBox.min.x = seg->minx;
        segBox.min.y = seg->miny;
        segBox.min.z = seg->minz;
        segBox.min.w = 1.0f;
        segBox.max.x = seg->maxx;
        segBox.max.y = seg->maxy;
        segBox.max.z = seg->maxz;
        segBox.max.w = 1.0f;
        remove_BA88((char*)cObjectInterface_getNash(), seg, &segBox);
        seg = seg->next;
    }
    return ((char*)this);
#else
    return (char*)new (this) cRailModifier(src);
#endif /* RETAIL_VTABLES */
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: the constructor retail's cRailModifier1 is the out-of-line form of. Reads the 48-byte state (BoundBox,
 * SplineId, Mesh) and the instance from the replay frame, rebuilds the transform and space node with buildXform(),
 * inserts Node under the stored BoundBox (octree list 2) and removes the spline's segments from that list. The box
 * is not recomputed.
 *
 * @param src  replay frame to read from (On Tour cBxReplayFrame*)
 */
cRailModifier::cRailModifier(cBxReplayFrame* src)
{
    SplineId = 0xFFFFFFFF;
    Next = 0;
    Prev = 0;
    src->read((char*)&BoundBox, 48);
    Instance = src->readReplayInstance();
    buildXform();
    insert_B708((char*)cObjectInterface_getNash(), Node, &BoundBox);
    tSplineRecord* track = splineRecord_B708(SplineId);
    tSplineSegmentRecord* seg = track->m_HeaderSeg;
    for (int i = 0; i < track->m_iNumSegments; i++) {
        tBoundBox bounds;
        bounds.MinPoint.x = seg->m_fvMin.m[0];
        bounds.MinPoint.y = seg->m_fvMin.m[1];
        bounds.MinPoint.z = seg->m_fvMin.m[2];
        bounds.MinPoint.w = 1.0f;
        bounds.MaxPoint.x = seg->m_fvMax.m[0];
        bounds.MaxPoint.y = seg->m_fvMax.m[1];
        bounds.MaxPoint.z = seg->m_fvMax.m[2];
        bounds.MaxPoint.w = 1.0f;
        remove_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/splinemodifier", cRailModifier__cRailModifier);
#ifdef SKIP_ASM
void operator_delete(int*);
extern "C" void* cObjectInterface_getNash();

struct sSmBox_BD70 {
    t4Vector min;
    t4Vector max;
};
struct sSmCell_BD70 {
    int level;
    int x, y, z;
};
struct sSmNode_BD70 {
    sSmNode_BD70* child[2][2][2];   // 0x00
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
struct sSmRoot_BD70 {
    sSmCell_BD70 cell;              // 0x00
    sSmNode_BD70* node;             // 0x10
};
struct sSmSeg_BD70 {
    char pad0[0x64];
    sSmSeg_BD70* next;              // 0x64
    char pad68[4];
    float minx, miny, minz;         // 0x6C
    float maxx, maxy, maxz;         // 0x78
};
struct sSmTrack_BD70 {
    char pad0[0x20];
    int count;                      // 0x20
    sSmSeg_BD70* first;             // 0x24
};
struct sSmSet_BD70 {
    char pad0[0x44];
    unsigned int* refs;             // 0x44
};
struct sSmWorld_BD70 {
    char pad0[0x8];
    sSmSet_BD70** sets;             // 0x8
};

extern "C" void* cObjectInterface_getWorld();
extern "C" void nash_Nash_findkey(void* out, const void* box);
extern "C" void nash_Cell_remnode(void* node, int idx, void* item, const void* target, const void* cur);
extern "C" void nash_Octant_addnode(void* root, int idx, void* item, const void* target);
extern char cRailModifier_vtbl[];
extern char cRailLink_vtbl[];

static inline sSmRoot_BD70* findRoot_BD70(char* w, const sSmCell_BD70& c)
{
    sSmRoot_BD70* r = (sSmRoot_BD70*)w;
    sSmRoot_BD70* rx = c.x >= 0 ? r : r + 4;
    sSmRoot_BD70* ry = c.y >= 0 ? rx : rx + 2;
    sSmRoot_BD70* rz = c.z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_BD70(char* w, void* item, const sSmBox_BD70* box)
{
    (*(int*)(w + 0xA0))++;
    sSmCell_BD70 c;
    nash_Nash_findkey(&c, box);
    sSmRoot_BD70* r = findRoot_BD70(w, c);
    nash_Cell_remnode(r->node, 2, item, &c, &r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_BD70(char* w, void* item, const sSmBox_BD70* box)
{
    sSmCell_BD70 c;
    nash_Nash_findkey(&c, box);
    nash_Octant_addnode(findRoot_BD70(w, c), 2, item, &c);
}

static inline sSmTrack_BD70* toTrack_BD70(unsigned int p)
{
    return (sSmTrack_BD70*)(p << 2);
}

static inline sSmTrack_BD70* refToTrack_BD70(WC_TAG_ARG v)
{
    unsigned int p = WC_TAG_LOC(v);
    if (p == 0) {
        return 0;
    }
    return toTrack_BD70(p);
}

struct sSmRef_BD70 {
    unsigned int id;

    sSmTrack_BD70* get()
    {
        sSmSet_BD70* set = (*(sSmWorld_BD70**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return refToTrack_BD70(set->refs[id >> 8]);
    }
};

#if RETAIL_VTABLES
// cRailLink::unlink under its C name, for the hand-written destructor below.
struct sSplineLink;
extern "C" void cRailLink_unlink(sSplineLink* link);

/**
 * Destroys a rail modifier: takes its rail-space node out of the Nash octree, re-inserts the spline's segments and
 * unlinks the rail.
 *
 * Removes Node from Nash with the rail's bound box (+0x10) and frees it, then inserts every segment of the rail's
 * spline (the reference at +0x30) back into Nash with its own segment box (w = 1.0). Restores the cRailLink_vtbl
 * base, unlinks the rail from its list (cRailLink_unlink, On Tour cRailLink::unlink) and frees the object when bit 0
 * of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cRailModifier__cRailModifier(cRailModifier* self, int flags)
{
    VPTR_OF(cRailLink, self) = (void**)cRailModifier_vtbl;
    remove_BD70((char*)cObjectInterface_getNash(), self->Node, (sSmBox_BD70*)(&self->BoundBox));
    operator_delete((int*)self->Node);
    sSmTrack_BD70* spline = ((sSmRef_BD70*)(&self->SplineId))->get();
    sSmSeg_BD70* seg = spline->first;
    for (int i = 0; i < spline->count; i++) {
        sSmBox_BD70 segBox;
        segBox.min.x = seg->minx;
        segBox.min.y = seg->miny;
        segBox.min.z = seg->minz;
        segBox.min.w = 1.0f;
        segBox.max.x = seg->maxx;
        segBox.max.y = seg->maxy;
        segBox.max.z = seg->maxz;
        segBox.max.w = 1.0f;
        insert_BD70((char*)cObjectInterface_getNash(), seg, &segBox);
        seg = seg->next;
    }
    VPTR_OF(cRailLink, self) = (void**)cRailLink_vtbl;
    cRailLink_unlink((sSplineLink*)self);
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a rail modifier: takes its rail-space node out of the Nash octree, re-inserts the spline's segments and
 * unlinks the rail.
 *
 * Removes Node from Nash with the rail's bound box and frees it, then inserts every segment of the rail's spline back
 * into Nash with its own segment box (w = 1.0). The cRailLink destructor then unlinks the rail from its list.
 */
cRailModifier::~cRailModifier()
{
    remove_B708((char*)cObjectInterface_getNash(), Node, &BoundBox);
    operator_delete((int*)Node);
    tSplineRecord* spline = splineRecord_B708(SplineId);
    tSplineSegmentRecord* seg = spline->m_HeaderSeg;
    for (int i = 0; i < spline->m_iNumSegments; i++) {
        tBoundBox bounds;
        bounds.MinPoint.x = seg->m_fvMin.m[0];
        bounds.MinPoint.y = seg->m_fvMin.m[1];
        bounds.MinPoint.z = seg->m_fvMin.m[2];
        bounds.MinPoint.w = 1.0f;
        bounds.MaxPoint.x = seg->m_fvMax.m[0];
        bounds.MaxPoint.y = seg->m_fvMax.m[1];
        bounds.MaxPoint.z = seg->m_fvMax.m[2];
        bounds.MaxPoint.w = 1.0f;
        insert_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("object/splinemodifier", cRailModifier_updateBoundBox);
#ifdef SKIP_ASM

/**
 * Refreshes a rail modifier's bound box from its instance node's box, grown by 100 on each side.
 *
 * Only when the instance's node (record +0xC) has a bound box (slot 44, hasBoundBox): BoundBox (+0x10)
 * becomes the node's getBoundBox (slot 45) result minus 100 at min and plus 100 at max. Otherwise the box is
 * left as it is.
 */
void cRailModifier::updateBoundBox()
{
    cInstanceNode* ownerObj = Instance->m_pActiveNode;
    if (ownerObj->hasBoundBox()) {
        ownerObj = Instance->m_pActiveNode;
        const tBoundBox* bounds = ownerObj->getBoundBox();
        (*(&BoundBox)) = *bounds;
        t4Vector margin;
        margin.x = 100.0f;
        margin.y = 100.0f;
        margin.z = 100.0f;
        margin.w = 0.0f;
        Vec4SubInPlaceSplitNoReorder((*(&(*(&BoundBox)).MinPoint)), margin);
        Vec4AddInPlaceSplitNoReorder((*(&(*(&BoundBox)).MaxPoint)), margin);
    }
}
#endif

