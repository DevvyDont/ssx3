#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "world/worldrecords.h"
#include "world/worldcache.h"
#include "render/ps2gridmesh.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/math3d.h"
#include "world/worldview.h"
#include "object/flexbridgenode.h"
#include "object/flexrailnode.h"
#include "render/simpletube.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "replay/bxreplayframe.h"
#include "object/instancenode.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/objectinterface.h"
#include "intersect/bxnash.h"
#include "object/railspacenode.h"
#include "bx/appman.h"
#include "object/flagset.h"
#include "object/flagnode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"

#ifdef SKIP_ASM
extern "C" void nash_Nash_movenode(void* world, int type, void* node, tBoundBox* box, tBoundBox* old);
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
// t4Vector with the constructors the original's vector class has (the hit position's scale is built in place).
struct t4VectorCtor : public t4Vector {
    t4VectorCtor() {}
    // t4vect::x()/y()/z()/w() in On Tour (component accessors returning a reference).
    float& X() { return x; }
    float& Y() { return y; }
    float& Z() { return z; }
    float& W() { return w; }
    t4VectorCtor(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_cFlexRailNode);
#ifdef SKIP_ASM
// EA's placement form of operator new (bx/memman: the tagged cMemMan allocation).
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

// A segment matrix with an empty constructor: retail's new[] of the segments has one (with a plain t4Matrix array the
// constructors get a smaller frame).
struct tFlexNodeMat : public t4Matrix {
    tFlexNodeMat() {}
};


/**
 * Constructs the flex-rail base of a float or spring rail (bucket 1) for a placed rail instance.
 *
 * Runs the record constructor cInstanceNode_cInstanceNode1, installs the flex-rail vtable cFlexRailNode_vtbl, sets RailFlags (+0x24) from def
 * +0x44 and NumNodes (+0x20) to the number of the 8 instance ids (def +0x4..+0x20) that are not -1. Allocates NumNodes
 * - 1 segment matrices ("FlexNodeMats", +0x50) and a "Tube" cSimpleTube (+0x58) with NumNodes * 8 - 9 segments.
 *
 * @param nodeType  node type (20 float rail, 21 spring rail)
 * @param instRecord  rail instance record
 * @param def  rail make-data
 */
cFlexRailNode::cFlexRailNode(tObjNodeType nodeType, tInstanceRecord* instRecord, tMakeFlexRailData* def)
    : cInstanceNode(1, nodeType, instRecord)
{
    int len = def->Flags;
    NumNodes = 0;
    RailFlags = len;
    for (int i = 0; i < 8; i++) {
        if ((&def->InstId1)[i] != tResourceID::kInvalidRID) {
            NumNodes += 1;
        }
    }
    t4Matrix** segs = &Mats;
    *segs = new ("FlexNodeMats", 0x20000000, 0) tFlexNodeMat[NumNodes - 1];
    Tube = new ("Tube", 0x20000000, 0) cSimpleTube(NumNodes * 8 - 9);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_cFlexRailNode1);
#ifdef SKIP_ASM
/**
 * Constructs the flex-rail base of a float or spring rail from a replay frame.
 *
 * Runs the replay constructor cInstanceNode_cInstanceNode, installs cFlexRailNode_vtbl, reads the 0x30-byte rail state at +0x20
 * (NumNodes, RailFlags, BoundBox) through the stream's read slot (vtable entry 2) and allocates Mats and Tube as
 * cFlexRailNode_cFlexRailNode does.
 *
 * @param bucket  update bucket
 * @param stream  replay stream to read from
 */
cFlexRailNode::cFlexRailNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    t4Matrix** segs = &Mats;
    stream->read((char*)&NumNodes, 0x30);
    *segs = new ("FlexNodeMats", 0x20000000, 0) tFlexNodeMat[NumNodes - 1];
    Tube = new ("Tube", 0x20000000, 0) cSimpleTube(NumNodes * 8 - 9);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", _$_13cFlexRailNode);
#ifdef SKIP_ASM
/**
 * Destroys a flexible rail node: frees its matrices (Mats) and deletes its tube (Tube, through its virtual destructor)
 * when it has them; the cInstanceNode part does the rest and frees it when asked.
 */
cFlexRailNode::~cFlexRailNode()
{
    void* buf = Mats;
    if (buf != 0) {
        cMemMan_free(buf);
    }
    delete Tube;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_update);
#ifdef SKIP_ASM
extern "C" void cFlexRailNode_updateSpaceHash(cFlexRailNode* self);

/**
 * Updates a flexible rail for one frame: calls its virtual slots 47 and 48, then updates its space hash.
 *
 * Slots 47 and 48 differ between the three vtables that use this update, and are empty in one of them; they are
 * probably per-type hooks that move the rail's points and matrices.
 */
void cFlexRailNode::update()
{
    updateNodes();
    updateMats();
    updateSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_updateSpaceHash);
#ifdef SKIP_ASM
/**
 * Recomputes a flexible rail's bounding box and moves it in the Nash space hash.
 *
 * The box comes from virtual slot 50 (cSpringRailNode_updateBoundBox: the rail elements' box, padded by 200); the node moves
 * from its old box to the new one as type 2.
 *
 */
void cFlexRailNode::updateSpaceHash()
{
    cFlexRailNode* self = this;
    tBoundBox* box = (&self->BoundBox);
    tBoundBox old = *(&self->BoundBox);
    self->updateBoundBox();
    nash_Nash_movenode(cObjectInterface_getNash(), 2, self->Node, box, &old);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_render);
#ifdef SKIP_ASM
extern int cFlexRailNode_render_initFlag;
extern float cFlexRailNode_render_t[8][4];


/**
 * Starts drawing a flex rail but draws nothing.
 *
 * Returns when the graphics manager's ClipBoundBox (slot 93) culls BoundBox (+0x30, +0x40). Otherwise fills the
 * 8-row basis table cFlexRailNode_render_t once (guard cFlexRailNode_render_initFlag) with (t^3, t^2, t, 1), clears
 * the draw state's first texture id and sets its blend bits to 4, then runs empty loops over the segments.
 *
 * Quirks: the loops have no body, so nothing is drawn; and rows 4 to 7 of the table repeat t = 3/7 instead of
 * continuing to 1.
 */
void cFlexRailNode::render()
{
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (ctx->ClipBoundBox(BoundBox.MinPoint, BoundBox.MaxPoint, ctx->GetNetMatrix()) == GM_CLIPCODE_OUTSIDE) return;
    if (cFlexRailNode_render_initFlag == 0) {
        cFlexRailNode_render_t[0][0] = 0.0f;
        cFlexRailNode_render_t[0][1] = 0.0f;
        cFlexRailNode_render_t[0][2] = 0.0f;
        cFlexRailNode_render_t[0][3] = 1.0f;
        cFlexRailNode_render_t[1][0] = 0.0029154522f;
        cFlexRailNode_render_t[1][1] = 0.020408165f;
        cFlexRailNode_render_t[1][2] = 1.0f / 7.0f;
        cFlexRailNode_render_t[1][3] = 1.0f;
        cFlexRailNode_render_t[2][0] = 0.023323618f;
        cFlexRailNode_render_t[2][1] = 0.08163266f;
        cFlexRailNode_render_t[2][2] = 0.2857143f;
        cFlexRailNode_render_t[2][3] = 1.0f;
        cFlexRailNode_render_t[3][0] = 0.078717224f;
        cFlexRailNode_render_t[3][1] = 0.1836735f;
        cFlexRailNode_render_t[3][2] = 0.42857146f;
        cFlexRailNode_render_t[3][3] = 1.0f;
        cFlexRailNode_render_t[4][0] = 0.078717224f;
        cFlexRailNode_render_t[4][1] = 0.1836735f;
        cFlexRailNode_render_t[4][2] = 0.42857146f;
        cFlexRailNode_render_t[4][3] = 1.0f;
        cFlexRailNode_render_t[5][0] = 0.078717224f;
        cFlexRailNode_render_t[5][1] = 0.1836735f;
        cFlexRailNode_render_t[5][2] = 0.42857146f;
        cFlexRailNode_render_t[5][3] = 1.0f;
        cFlexRailNode_render_t[6][0] = 0.078717224f;
        cFlexRailNode_render_t[6][1] = 0.1836735f;
        cFlexRailNode_render_t[6][2] = 0.42857146f;
        cFlexRailNode_render_t[6][3] = 1.0f;
        cFlexRailNode_render_t[7][0] = 0.078717224f;
        cFlexRailNode_render_t[7][1] = 0.1836735f;
        cFlexRailNode_render_t[7][2] = 0.42857146f;
        cFlexRailNode_render_t[7][3] = 1.0f;
        cFlexRailNode_render_initFlag = 1;
    }
    ctx->m_pCurrentDrawState->m_textureState.m_texid[0] = -1;
    ctx->m_pCurrentDrawState->m_bitGroups[1] = (((int)(ctx->m_pCurrentDrawState)->m_bitGroups[1]) & ~0x7C) | 4;
    int n = NumNodes - 1;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < 8; j++) {
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_splineIntersect);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm (out = m * v).
static inline t4VectorCtor fbApply_8290(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor out;
    __asm__(
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    t4VectorCtor out;
    out.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    out.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    out.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    out.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4VectorCtor fbSub_8290(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4VectorCtor fbAdd_8290(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorCtor fbScale_8290(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline t4VectorCtor fbNormalize_8290(const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// splineEval / splineSlope (On Tour names): the cubic segment and its derivative at t.
// On Tour: splineEval_8290(const t4Matrix&, float): the point at t, (t^3, t^2, t, 1) through the coefficient rows.
static inline t4VectorCtor splineEval_8290(const t4Matrix& mat, float t)
{
    t4VectorCtor v;
    v.W() = 1.0f;
    v.Z() = t;
    v.Y() = t * v.Z();
    v.X() = t * v.Y();
    return fbApply_8290(&mat, v);
}

// On Tour: splineSlope_8290(const t4Matrix&, float): the tangent at t, (3t^2, 2t, 1, 0).
static inline t4VectorCtor splineSlope_8290(const t4Matrix& mat, float t)
{
    t4VectorCtor v;
    v.W() = 0.0f;
    v.Z() = 1.0f;
    v.Y() = t * 2.0f;
    v.X() = t * (t * 3.0f);
    return fbApply_8290(&mat, v);
}

static inline float bracket_8290(float lo, float x, float hi)
{
    float r;
    if (x >= lo) {
        r = MinOf(x, hi);
    } else {
        r = lo;
    }
    return r;
}



extern t4VectorCtor t4vect_Zero_view __asm__("t4vect_Zero");

// tIntersectInfo::Init (On Tour name).
static inline void Init_8290(tIntersectInfo* h)
{
    h->HitType = 2;
    h->Patch = 0;
    h->Inst = 0;
    h->Spline = 0;
    h->Mesh = -1;
    h->Face = -1;
    h->Seg = -1;
    h->Stype = -1;
    h->Ivel = t4vect_Zero_view;
    h->Iangvel = t4vect_Zero_view;
    h->T = 0.0f;
    h->u = 0.0f;
    h->v = 0.0f;
}

// The golden-section brackets per coarse sample (rodata).
extern float D_0048E7D8[5];
extern float D_0048E7F0[5];

/**
 * Finds the point of a flex rail's spline closest to bpos and records it as a hit when it beats the best so far.
 *
 * Skipped unless RailFlags (+0x24) shares a bit with splineFilterMask. For each segment matrix (+0x50, P(t) = M * (t^3,
 * t^2, t, 1)) it samples t = 0, 0.25, ... 1, projects bpos onto each chord to pick the nearest quarter, takes the
 * search bracket for it from D_0048E7D8/D_0048E7F0 and narrows it by golden-section search (at most 24 steps, until the
 * bracket is under 0.0005). When *hit is 0 or the distance beats *dist, it sets *hit and *dist and fills intInfo: type
 * 2, position, unit tangent, Instance as the object, the mesh from vtable entry 49 (getMesh), the segment, t and the
 * surface type from the instance's collide record (Surfaces[mesh].Stype; eST_Undefined becomes eST_Default).
 * minBpos and maxBpos are not used.
 *
 * Quirk: the chord projection is clamped at 0 but not at 1.
 *
 * @param minBpos  minimum corner of the query box (unused)
 * @param maxBpos  maximum corner of the query box (unused)
 * @param bpos  query point
 * @param splineFilterMask  rail flag bits to accept
 * @param hit  set to 1 when a hit is recorded
 * @param dist  best distance so far; updated on a hit
 * @param intInfo  intersect info filled on a hit
 */
void cFlexRailNode::splineIntersect(const t4Vector* minBpos, const t4Vector* maxBpos, const t4Vector* bpos,
                                    unsigned int splineFilterMask, int* hit, float* dist, tIntersectInfo* intInfo)
{
    if (((unsigned int)RailFlags & splineFilterMask) == 0) {
        return;
    }
    for (int seg = 0; seg < NumNodes - 1; seg++) {
        int i;
        t4VectorCtor lastp;
        const float kTopSplit = 0.618034f;
        const float kBottomSplit = 1.0f - kTopSplit;
        float distLo, distMidLo, distMidHi, distHi;
        float x0 = 0.0f;
        float x3 = 1.0f;
        t4VectorCtor nextp;
        t4VectorCtor tmp;
        const t4Matrix& mat = Mats[seg];
        lastp = splineEval_8290(mat, x0);
        float cd = Vec4Length(fbSub_8290(*bpos, lastp));
        int ci = 0;
        for (i = 1; i < 5; i++) {
            nextp = splineEval_8290(mat, i * 0.25f);
            tmp = fbSub_8290(nextp, lastp);
            float chordParam = Vec4Dot(fbSub_8290(*bpos, lastp), tmp) / Vec4Dot(tmp, tmp);
            chordParam = bracket_8290(0.0f, chordParam, 1.0f);
            tmp = fbAdd_8290(lastp, fbScale_8290(tmp, chordParam));
            float chordDist = Vec4Length(fbSub_8290(*bpos, tmp));
            if (chordDist < cd) {
                ci = i;
                cd = chordDist;
            }
            lastp = nextp;
        }
        float minx[5];
        __builtin_memcpy(minx, D_0048E7D8, sizeof(minx));
        float maxx[5];
        __builtin_memcpy(maxx, D_0048E7F0, sizeof(maxx));
        x0 = minx[ci];
        x3 = maxx[ci];
        float x1 = x0 + (x3 - x0) * kBottomSplit;
        float x2 = x0 + (x3 - x0) * kTopSplit;
        float lastd, lastt;
        lastp = splineEval_8290(mat, x0);
        distLo = Vec4Length(fbSub_8290(lastp, *bpos));
        lastp = splineEval_8290(mat, x1);
        distMidLo = Vec4Length(fbSub_8290(lastp, *bpos));
        lastp = splineEval_8290(mat, x2);
        distMidHi = Vec4Length(fbSub_8290(lastp, *bpos));
        lastp = splineEval_8290(mat, x3);
        distHi = Vec4Length(fbSub_8290(lastp, *bpos));
        lastd = distMidHi;
        lastt = x2;
        for (i = 0; i < 24; i++) {
            if (AbsF(x3 - x0) <= 0.0005f) {
                break;
            }
            if (distMidHi < distMidLo) {
                x0 = x1;
                x1 = x2;
                x2 = kTopSplit * x1 + kBottomSplit * x3;
                lastp = splineEval_8290(mat, x2);
                float tmp = Vec4Length(fbSub_8290(lastp, *bpos));
                distLo = distMidLo;
                distMidLo = distMidHi;
                distMidHi = tmp;
                lastt = x2;
                lastd = tmp;
            } else {
                x3 = x2;
                x2 = x1;
                x1 = kTopSplit * x2 + kBottomSplit * x0;
                lastp = splineEval_8290(mat, x1);
                float tmp = Vec4Length(fbSub_8290(lastp, *bpos));
                distHi = distMidHi;
                distMidHi = distMidLo;
                distMidLo = tmp;
                lastt = x1;
                lastd = tmp;
            }
        }
        if (*hit == 0 || lastd < *dist) {
            *hit = 1;
            *dist = lastd;
            Init_8290(intInfo);
            intInfo->Ipos = lastp;
            intInfo->Inorm = fbNormalize_8290(splineSlope_8290(mat, lastt));
            intInfo->Inst = Instance;
            intInfo->Mesh = getMesh(seg);
            intInfo->Seg = seg;
            intInfo->Spline = 0;
            intInfo->T = lastt;
            int mesh = intInfo->Mesh;
            if (mesh <= 0) {
                mesh = 0;
            }
            short* surf = &Instance->m_pCollideRecord->Surfaces[mesh].Stype;
            if (*surf == eST_Undefined) {
                intInfo->Stype = eST_Default;
            } else {
                intInfo->Stype = *surf;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the flex-rail base of a float or spring rail to a replay frame.
 *
 * Writes the instance-node part (cInstanceNode_writeToReplayFrame), then the 0x30-byte rail state at +0x20 (NumNodes,
 * RailFlags, BoundBox) through the stream's write slot (vtable entry 1).
 *
 * @param stream  replay stream to write to
 */
void cFlexRailNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    stream->write((const char*)&NumNodes, 0x30);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_addSpaceHash);
#ifdef SKIP_ASM
extern "C" void nash_Nash_findkey(nash_CellKey* out, void* box);

/**
 * Registers a flex rail in the Nash rail-space octree through a new space node.
 *
 * Allocates a 0x10-byte cFlexRailSpaceNode ("FlexRailSpaceNode") with type 3 (+0x8) and this node as its
 * owner (+0xC), keeps it in Node (+0x54) and inserts it into octree list 2 under the bound box at +0x30.
 */
void cFlexRailNode::addSpaceHash()
{
    cFlexRailSpaceNode* n = (cFlexRailSpaceNode*)cMemMan_alloc(0x10, "FlexRailSpaceNode", 0x20000000, 0);
    n->FlexNode = this;
    n->type = 3;
    Node = (cFlexRailSpaceNode*)n;
    nash_Octant* cell = (nash_Octant*)cObjectInterface_getNash();
    cFlexRailSpaceNode* node = Node;
    nash_CellKey key;
    nash_Nash_findkey(&key, (char*)&BoundBox);
    nash_Octant* cellX = key.x < 0 ? cell + 4 : cell;
    nash_Octant* cellXY = key.y < 0 ? cellX + 2 : cellX;
    nash_Octant* cellXYZ = key.z < 0 ? cellXY + 1 : cellXY;
    cellXYZ->addnode(2, (nash_Node*)node, &key);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFlexRailNode_remSpaceHash);
#ifdef SKIP_ASM
static inline int octEmpty_8C48(nash_Cell* o)
{
    if (o->children[0][0][0] != 0 || o->children[0][0][1] != 0 || o->children[0][1][0] != 0 || o->children[0][1][1] != 0
        || o->children[1][0][0] != 0 || o->children[1][0][1] != 0 || o->children[1][1][0] != 0 || o->children[1][1][1] != 0) {
        return 0;
    }
    for (int i = 0; i < 3; i++) {
        if (((void**)&o->nodesinside[0])[i] != 0) {
            return 0;
        }
    }
    return 1;
}

/**
 * Removes a flex rail from the world space hash.
 *
 * Takes the space hash (cObjectInterface_getNash), bumps its deletecount, finds the hash key of BoundBox
 * (nash_Nash_findkey), picks the octant from the key's sign bits and removes the rail's hash node (Node) from that
 * cell's list 2 (nash_Cell_remnode). An octant left with no children and no lists is deleted. Finally deletes the hash
 * node and nulls Node.
 */
void cFlexRailNode::remSpaceHash()
{
    cBXNash* nash = (cBXNash*)cObjectInterface_getNash();
    cFlexRailSpaceNode* node = Node;
    nash->deletecount++;
    nash_Octant* cell = nash->octant[0][0];
    nash_CellKey key;
    nash_Nash_findkey(&key, (char*)&BoundBox);
    nash_Octant* cellX = key.x < 0 ? cell + 4 : cell;
    nash_Octant* cellXY = key.y < 0 ? cellX + 2 : cellX;
    nash_Octant* cellXYZ = key.z < 0 ? cellXY + 1 : cellXY;
    nash_Octant* octant = cellXYZ;
    octant->rootcell->remnode(2, (nash_Node*)node, &key, (const nash_CellKey*)octant);
    if (octEmpty_8C48(octant->rootcell)) {
        operator_delete((int*)(octant->rootcell));
        octant->rootcell = 0;
    }
    operator_delete((int*)Node);
    Node = 0;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_cFloatRailNode);
#ifdef SKIP_ASM
struct sFrBoxRail;
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");


// tResourceID with EA's inline constructor to the invalid id (retail fills the local id array with -1 first).
struct tRailInstId : public tResourceID {
    tRailInstId() : tResourceID(0xFFFFFFFF) {}
};

// tFloatRailNode with EA's inline constructor: a new node's InstId starts invalid (retail's new[] runs a constructor
// loop storing -1 at +0x40).
struct tFloatRailNodeInit : public tFloatRailNode {
    tFloatRailNodeInit() { InstId = 0xFFFFFFFF; }
};

/**
 * Constructs a float rail (node type 20) for a placed rail instance.
 *
 * Runs the flex-rail constructor cFlexRailNode_cFlexRailNode, installs cFloatRailNode_vtbl and copies LSpring, LDamp
 * and ForceScale from the make data. Allocates NumNodes 0x50-byte nodes (Nodes, "FloatRailNodes"); each gets the next
 * valid instance id (InstId1..8) and mesh (Mesh1..8), zero Vel and Force, and its Pos and OPos from the mesh position
 * (cFloatRailNode_getPosition). Then builds the segment matrices (cFloatRailNode_updateMats), BoundBox
 * (cFloatRailNode_updateBoundBox) and the space hash entry (cFlexRailNode_addSpaceHash).
 *
 * @param instRecord  rail instance record
 * @param desc  float rail make-data
 */
cFloatRailNode::cFloatRailNode(tInstanceRecord* instRecord, tMakeFloatRailData* desc)
    : cFlexRailNode(ATYPE_FLOATRAIL, instRecord, (tMakeFlexRailData*)desc)
{
    LSpring = desc->LSpring;
    LDamp = desc->LDamp;
    ForceScale = desc->ForceScale;
    tRailInstId refs[8];
    int bones[8];
    int n = 0;
    unsigned int* ids = &desc->InstId1;
    int* bn = &desc->Mesh1;
    for (int i = 0; i < 8; i++, ids++, bn++) {
        unsigned int id = *ids;
        if (id != tResourceID::kInvalidRID) {
            refs[n].m_uiRID = id;
            bones[n] = *bn;
            n++;
        }
    }
    tFloatRailNode*& nodes = Nodes;
    nodes = new ("FloatRailNodes", 0x20000000, 0) tFloatRailNodeInit[NumNodes];
    for (int j = 0; j < NumNodes; j++) {
        Nodes[j].InstId = refs[j].m_uiRID;
        Nodes[j].Mesh = bones[j];
        Nodes[j].Vel = t4vect_Zero;
        Nodes[j].Force = t4vect_Zero;
        getPosition(Nodes[j]);
        Nodes[j].OPos = Nodes[j].Pos;
    }
    cFloatRailNode::updateMats();
    cFloatRailNode::updateBoundBox();
    addSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_cFloatRailNode1);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label



/**
 * Constructs a float rail from a replay frame.
 *
 * Runs cFlexRailNode_cFlexRailNode1, installs cFloatRailNode_vtbl, reads LSpring/LDamp/ForceScale (0xC bytes) and
 * the NumNodes * 0x50 node array (Nodes, allocated as "FloatRailNodes"), then rebuilds the matrices
 * (cFloatRailNode_updateMats), BoundBox (cFloatRailNode_updateBoundBox) and space hash entry
 * (cFlexRailNode_addSpaceHash).
 *
 * @param bucket  update bucket
 * @param stream  replay stream to read from
 */
cFloatRailNode::cFloatRailNode(int bucket, cBxReplayFrame* stream) : cFlexRailNode(bucket, stream)
{
    stream->read((char*)&LSpring, 0xC);
    tFloatRailNode** nodes = &Nodes;
    *nodes = new ("FloatRailNodes", 0x20000000, 0) tFloatRailNodeInit[NumNodes];
    stream->read((char*)Nodes, NumNodes * 80);
    this->cFloatRailNode::updateMats();
    this->cFloatRailNode::updateBoundBox();
    this->addSpaceHash();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flexrailnode", _$_14cFloatRailNode);
#ifdef SKIP_ASM
/**
 * Destroys a floating rail node: takes it out of the space hash (remSpaceHash) and frees its rail nodes (Nodes); the
 * cFlexRailNode part does the rest and frees it when asked.
 */
cFloatRailNode::~cFloatRailNode()
{
    remSpaceHash();
    void* railNodes = Nodes;
    if (railNodes != 0) {
        cMemMan_free(railNodes);
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_updateBoundBox);
#ifdef SKIP_ASM
struct sFrBoxElem {
    char pad_0x00[0x20];
    t4Vector pos; // 0x20
    char pad_0x30[0x20];
};

struct sFrBoxRail {
    char pad_0x00[0x20];
    int count;          // 0x20
    char pad_0x24[0xC];
    t4Vector min;     // 0x30
    t4Vector max;     // 0x40
    char pad_0x50[0x20];
    sFrBoxElem* elems;  // 0x70
};

// PORT: PS2-only VU0 inline asm (vector sub-assign).
static inline void vu0SubFRBox(t4Vector& dst, t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(dst)
        : "m"(dst), "m"(b));
#else
    dst.x -= b.x;
    dst.y -= b.y;
    dst.z -= b.z;
    dst.w -= b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add-assign).
static inline void vu0AddFRBox(t4Vector& dst, t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(dst)
        : "m"(dst), "m"(b));
#else
    dst.x += b.x;
    dst.y += b.y;
    dst.z += b.z;
    dst.w += b.w;
#endif /* EE_INLINE_ASM */
}

/**
 * Recomputes a float rail's BoundBox from its node positions, padded by 200 on each axis.
 */
// bounding box of the rail elements, padded by 200 on x/y/z
void cFloatRailNode::updateBoundBox()
{
    sFrBoxElem* points = (sFrBoxElem*)Nodes;
    int n = NumNodes;
    BoundBox.MinPoint = BoundBox.MaxPoint = points[0].pos;
    for (int i = 1; i < n; i++) {
        t4Vector* point = &points[i].pos;
        if (point->x < BoundBox.MinPoint.x) {
            BoundBox.MinPoint.x = point->x;
        }
        if (point->y < BoundBox.MinPoint.y) {
            BoundBox.MinPoint.y = point->y;
        }
        if (point->z < BoundBox.MinPoint.z) {
            BoundBox.MinPoint.z = point->z;
        }
        if (point->x > BoundBox.MaxPoint.x) {
            BoundBox.MaxPoint.x = point->x;
        }
        if (point->y > BoundBox.MaxPoint.y) {
            BoundBox.MaxPoint.y = point->y;
        }
        if (point->z > BoundBox.MaxPoint.z) {
            BoundBox.MaxPoint.z = point->z;
        }
    }
    t4Vector margin;
    margin.x = 200.0f;
    margin.y = 200.0f;
    margin.z = 200.0f;
    margin.w = 0.0f;
    vu0SubFRBox(BoundBox.MinPoint, margin);
    vu0AddFRBox(BoundBox.MaxPoint, margin);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_getPosition);
#ifdef SKIP_ASM
struct sFrNodeMtx {
    t4Vector r[4];
};

cWorld* cObjectInterface_getWorld_view() __asm__("cObjectInterface_getWorld");
extern "C" void cInstanceNode_buildMeshMat(void* model, int bone, sFrNodeMtx* out);

static inline tInstanceRecord* refToInstance(unsigned int p)
{
    return (tInstanceRecord*)(p << 2);
}

// The instance record that resource id @p id names, or 0 when its section is not loaded or its slot is empty: the
// section's cache table keeps each instance (type 3) as its address >> 2 (EA's inline world-cache lookup; the same
// one as src/object/multiparticle.cpp's lookup58260).
static inline tInstanceRecord* getRailInstance(const unsigned int& id)
{
    cWorldCacheTable* table = cObjectInterface_getWorld_view()->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (table == 0) {
        return 0;
    }
    unsigned int p = table->m_pCacheTable[3].m_pDataTag[id >> 8].m_bfuiMemLoc;
    if (p == 0) {
        return 0;
    }
    return refToInstance(p);
}


/**
 * Sets a float rail node's Pos and OPos to the current position of its mesh.
 *
 * Builds the mesh matrix of the node's instance and mesh (cInstanceNode_buildMeshMat) and copies its translation.
 *
 * @param node  rail node to update
 */
void cFloatRailNode::getPosition(tFloatRailNode& node) const
{
    sFrNodeMtx boneMat;
    cInstanceNode_buildMeshMat(getRailInstance(node.InstId), node.Mesh, &boneMat);
    t4Vector bonePos = boneMat.r[3];
    node.OPos = bonePos;
    node.Pos = bonePos;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_updateMats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).





typedef int tMmiQuad __attribute__((mode(TI)));

// PORT: hand-written MMI 4x4 transpose in place (lq/pextlw/pextuw/pcpyld/pcpyud/sq: no gcc 2.95 pattern); a port
// swaps m[i][j] and m[j][i] in plain C.
#if EE_INLINE_ASM
#define MMI_TRANSPOSE4(m)                                                                                              \
    {                                                                                                                  \
        tMmiQuad r0_, r1_, r2_, r3_, t0_, t1_, t2_, t3_;                                                               \
        __asm__ __volatile__(                                                                                          \
            "lq      %0, 0x0(%8)\n"                                                                                    \
            "lq      %1, 0x10(%8)\n"                                                                                   \
            "lq      %2, 0x20(%8)\n"                                                                                   \
            "lq      %3, 0x30(%8)\n"                                                                                   \
            "pextlw  %4, %1, %0\n"                                                                                     \
            "pextuw  %5, %1, %0\n"                                                                                     \
            "pextlw  %6, %3, %2\n"                                                                                     \
            "pextuw  %7, %3, %2\n"                                                                                     \
            "pcpyld  %0, %6, %4\n"                                                                                     \
            "pcpyud  %1, %4, %6\n"                                                                                     \
            "pcpyld  %2, %7, %5\n"                                                                                     \
            "pcpyud  %3, %5, %7\n"                                                                                     \
            "sq      %0, 0x0(%8)\n"                                                                                    \
            "sq      %1, 0x10(%8)\n"                                                                                   \
            "sq      %2, 0x20(%8)\n"                                                                                   \
            "sq      %3, 0x30(%8)\n"                                                                                   \
            : "=&r"(r0_), "=&r"(r1_), "=&r"(r2_), "=&r"(r3_), "=&r"(t0_), "=&r"(t1_), "=&r"(t2_), "=&r"(t3_)          \
            : "r"(m)                                                                                                   \
            : "memory");                                                                                               \
    }
#else
// The host transposes through a plain array: element (i, j) of the result is element (j, i) of the input.
#define MMI_TRANSPOSE4(m)                                                                                              \
    {                                                                                                                  \
        float in_[4][4], out_[4][4];                                                                                   \
        __builtin_memcpy(in_, (m), sizeof(in_));                                                                       \
        for (int i_ = 0; i_ < 4; i_++)                                                                                 \
            for (int j_ = 0; j_ < 4; j_++)                                                                             \
                out_[i_][j_] = in_[j_][i_];                                                                            \
        __builtin_memcpy((m), out_, sizeof(out_));                                                                     \
    }
#endif /* EE_INLINE_ASM */

static inline void set4_92A8(t4Vector& r, float x, float y, float z, float w)
{
    r.x = x; r.y = y; r.z = z; r.w = w;
}

// Component @p i (0 x, 1 y, 2 z, 3 w) of @p v, read through its address as EA's vector index operator does.
static inline const float& component_92A8(const t4Vector& v, int i)
{
    return (&v.x)[i];
}

// Spline basis matrix for control points a, b, c, d.
static inline void updateMat_92A8(t4Matrix& out, const t4Vector& a, const t4Vector& b, const t4Vector& c,
                                  const t4Vector& d)
{
    t4Matrix L;
    t4Vector v;
    set4_92A8(L.row[1], component_92A8(a, 0), component_92A8(b, 0), component_92A8(c, 0), component_92A8(d, 0));
    Mat4MulVecOut(L.row[2], L.row[1], CatmullRom);
    L.row[0] = L.row[2];
    set4_92A8(L.row[2], component_92A8(a, 1), component_92A8(b, 1), component_92A8(c, 1), component_92A8(d, 1));
    Mat4MulVecOut(L.row[3], L.row[2], CatmullRom);
    L.row[1] = L.row[3];
    set4_92A8(L.row[3], component_92A8(a, 2), component_92A8(b, 2), component_92A8(c, 2), component_92A8(d, 2));
    Mat4MulVecOut(v, L.row[3], CatmullRom);
    L.row[2] = v;
    out.row[0] = L.row[0];
    out.row[1] = L.row[1];
    out.row[2] = L.row[2];
    L.row[3].x = 0.0f;
    L.row[3].y = 0.0f;
    L.row[3].z = 0.0f;
    L.row[3].w = 1.0f;
    out.row[3] = L.row[3];
    MMI_TRANSPOSE4(&out);
}

/**
 * Rebuilds a float rail's segment matrices from its node positions.
 *
 * Each segment matrix (Mats) is the cubic for that segment built from the four surrounding node positions with the
 * basis CatmullRom; the first and last segments repeat the end node as the missing control point.
 *
 * @param selfv  the float rail
 */
// PORT: hand-written MMI 4x4 transpose (MMI_TRANSPOSE4: lq/pextlw/pextuw/pcpyld/pcpyud/sq, no gcc 2.95 pattern;
// retail's registers differ per call site, so an operand asm) plus VU0 macro asm; a port replaces them with a
// plain C transpose and a C vector-matrix product.
void cFloatRailNode::updateMats()
{
    cFloatRailNode* self = this;
    int i = 1;
    updateMat_92A8(self->Mats[0], self->Nodes[0].Pos, self->Nodes[0].Pos, self->Nodes[1].Pos, self->Nodes[2].Pos);
    for (; i < self->NumNodes - 2; i++) {
        updateMat_92A8(self->Mats[i], self->Nodes[i - 1].Pos, self->Nodes[i].Pos, self->Nodes[i + 1].Pos,
                       self->Nodes[i + 2].Pos);
    }
    updateMat_92A8(self->Mats[i], self->Nodes[i - 1].Pos, self->Nodes[i].Pos, self->Nodes[i + 1].Pos,
                   self->Nodes[i + 1].Pos);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_applyForce);
#ifdef SKIP_ASM
/**
 * Adds a force at a hit point to the two float rail nodes around it.
 *
 * Does nothing when the hit segment (Seg) is negative. Otherwise node Seg gets offset * (1 - T) and node Seg + 1 gets
 * offset * T added to its Force.
 *
 * @param node  intersect info of the hit (its Seg and T)
 * @param offset  force to apply
 */
void cFloatRailNode::applyForce(const tIntersectInfo& node, const t4Vector& offset)
{
    if (node.Seg >= 0) {
        Vec4AddInPlaceSplitByValue(Nodes[node.Seg].Force, Vec4Scale(offset, 1.0f - node.T));
        Vec4AddInPlaceSplitByValue(Nodes[node.Seg + 1].Force, Vec4Scale(offset, node.T));
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_updateIntersectInfo);
#ifdef SKIP_ASM
/**
 * Adds the float rail's velocity at the hit point to an intersect info.
 *
 * Does nothing when the hit segment (Seg) is negative. Otherwise adds Vel[Seg] * T + Vel[Seg + 1] * (1 - T) to the
 * info's Ivel.
 *
 * Likely bug: the weights are the reverse of cFloatRailNode_applyForce, which gives node seg the (1 - t) share.
 *
 * @param node  intersect info of the hit
 */
void cFloatRailNode::updateIntersectInfo(tIntersectInfo& node)
{
    if (node.Seg >= 0) {
        Vec4AddInPlaceSplitByValue(node.Ivel, Vec4Scale(Nodes[node.Seg].Vel, node.T));
        Vec4AddInPlaceSplitByValue(node.Ivel, Vec4Scale(Nodes[node.Seg + 1].Vel, 1.0f - node.T));
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_updateNodes);
#ifdef SKIP_ASM
// View (cFloatRailNode_cFloatRailNode earlier in this unit declares it with its own type).

/**
 * Steps the float rail's spring simulation by one update.
 *
 * For each node: snaps Pos and OPos back to the mesh (cFloatRailNode_getPosition) while the instance has an active node
 * (m_pActiveNode); accel = -(Pos - OPos) * LSpring + Force * ForceScale - Vel * LDamp; Pos += Vel * dt; Vel += accel *
 * dt (dt from cObjectInterface_getUpdateTime); Force is cleared.
 */
void cFloatRailNode::updateNodes()
{
    float dt = cObjectInterface_getUpdateTime();
    tFloatRailNode* n = Nodes;
    for (int i = 0; i < NumNodes; i++, n++) {
        if (getRailInstance(n->InstId)->m_pActiveNode)
            getPosition(*n);
        // The three cFloatRailNodeState words (LSpring, LDamp, ForceScale): retail keeps their address in a register
        // and reads ForceScale as its third word.
        float* state = &LSpring;
        float ks = -LSpring;
        t4Vector acc = Vec4Add(Vec4Scale(Vec4Sub((*(&n->Pos)), (*(&n->OPos))), ks),
                                    Vec4Scale((*(&n->Force)), state[2]));
        Vec4AddInPlaceSplitByValue(acc, Vec4Scale((*(&n->Vel)), -LDamp));
        Vec4AddInPlaceSplitByValue((*(&n->Pos)), Vec4Scale((*(&n->Vel)), dt));
        Vec4AddInPlaceSplitByValue((*(&n->Vel)), Vec4Scale(acc, dt));
        (*(&n->Force)) = t4vect_Zero;
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cFloatRailNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a float rail to a replay frame.
 *
 * Writes the flex-rail base (cFlexRailNode_writeToReplayFrame), LSpring/LDamp/ForceScale (+0x60, 0xC bytes) and the NumNodes * 0x50 node
 * array (+0x70).
 *
 * @param stream  replay stream to write to
 */
void cFloatRailNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cFlexRailNode::writeToReplayFrame(stream);
    stream->write((const char*)&LSpring, 0xC);
    stream->write((const char*)Nodes, NumNodes * 80);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_cSpringRailNode);
#ifdef SKIP_ASM
struct sFrBoxRail60;


// tSpringRailNode with EA's inline constructor: a new node's InstId starts invalid (retail's new[] runs a constructor
// loop storing -1 at +0x50).
struct tSpringRailNodeInit : public tSpringRailNode {
    tSpringRailNodeInit() { InstId = 0xFFFFFFFF; }
};

/**
 * Constructs a spring rail (node type 21) for a placed rail instance.
 *
 * Runs the flex-rail constructor cFlexRailNode_cFlexRailNode, installs cSpringRailNode_vtbl and copies ASpring, ADamp
 * and TorqueScale from the make data. Allocates NumNodes 0x60-byte nodes (Nodes, "SpringRailNodes"); each gets the
 * next valid instance id and mesh, zero V/O/W/T and its P from the mesh position (cSpringRailNode_getPosition). V of
 * each node becomes the vector to the next node's P. Then builds the segment matrices (cSpringRailNode_updateMats),
 * BoundBox (cSpringRailNode_updateBoundBox) and the space hash entry (cFlexRailNode_addSpaceHash).
 *
 * @param instRecord  rail instance record
 * @param desc  spring rail make-data
 */
cSpringRailNode::cSpringRailNode(tInstanceRecord* instRecord, tMakeSpringRailData* desc)
    : cFlexRailNode(ATYPE_SPRINGRAIL, instRecord, (tMakeFlexRailData*)desc)
{
    ASpring = desc->ASpring;
    ADamp = desc->ADamp;
    TorqueScale = desc->TorqueScale;
    tRailInstId refs[8];
    int bones[8];
    int n = 0;
    unsigned int* ids = &desc->InstId1;
    int* bn = &desc->Mesh1;
    for (int i = 0; i < 8; i++, ids++, bn++) {
        unsigned int id = *ids;
        if (id != tResourceID::kInvalidRID) {
            refs[n].m_uiRID = id;
            bones[n] = *bn;
            n++;
        }
    }
    tSpringRailNode*& nodes = Nodes;
    nodes = new ("SpringRailNodes", 0x20000000, 0) tSpringRailNodeInit[NumNodes];
    for (int j = 0; j < NumNodes; j++) {
        Nodes[j].InstId = refs[j].m_uiRID;
        Nodes[j].Mesh = bones[j];
        Nodes[j].W = t4vect_Zero;
        Nodes[j].T = t4vect_Zero;
        Nodes[j].O = t4vect_Zero;
        Nodes[j].V = t4vect_Zero;
        getPosition(Nodes[j]);
    }
    for (int k = 0; k < NumNodes - 1; k++) {
        Nodes[k].V = Vec4SubNoClobber(Nodes[k + 1].P, Nodes[k].P);
    }
    cSpringRailNode::updateMats();
    cSpringRailNode::updateBoundBox();
    addSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_cSpringRailNode1);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label



/**
 * Constructs a spring rail from a replay frame.
 *
 * Runs cFlexRailNode_cFlexRailNode1, installs cSpringRailNode_vtbl, reads ASpring/ADamp/TorqueScale (0xC bytes) and
 * the NumNodes * 0x60 node array (Nodes, "SpringRailNodes"), then rebuilds the matrices (cSpringRailNode_updateMats)
 * and the space hash entry. Unlike the float rail's replay ctor it does not recompute BoundBox (it comes back from the
 * replay state).
 *
 * @param bucket  update bucket
 * @param stream  replay stream to read from
 */
cSpringRailNode::cSpringRailNode(int bucket, cBxReplayFrame* stream) : cFlexRailNode(bucket, stream)
{
    stream->read((char*)&ASpring, 0xC);
    tSpringRailNode** nodes = &Nodes;
    *nodes = new ("SpringRailNodes", 0x20000000, 0) tSpringRailNodeInit[NumNodes];
    stream->read((char*)Nodes, NumNodes * 0x60);
    this->cSpringRailNode::updateMats();
    this->addSpaceHash();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flexrailnode", _$_15cSpringRailNode);
#ifdef SKIP_ASM
/**
 * Destroys a spring rail node: takes it out of the space hash (remSpaceHash) and frees its rail nodes (Nodes); the
 * cFlexRailNode part does the rest and frees it when asked.
 */
cSpringRailNode::~cSpringRailNode()
{
    remSpaceHash();
    void* railNodes = Nodes;
    if (railNodes != 0) {
        cMemMan_free(railNodes);
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_updateBoundBox);
#ifdef SKIP_ASM
struct sFrBoxElem60 {
    t4Vector pos; // 0x00
    char pad_0x10[0x50];
};

struct sFrBoxRail60 {
    char pad_0x00[0x20];
    int count;           // 0x20
    char pad_0x24[0xC];
    t4Vector min;      // 0x30
    t4Vector max;      // 0x40
    char pad_0x50[0x20];
    sFrBoxElem60* elems; // 0x70
};

/**
 * Recomputes a spring rail's BoundBox from its node positions, padded by 200 on each axis.
 */
// PORT: PS2-only VU0 inline asm (vector sub-assign).
// PORT: PS2-only VU0 inline asm (vector add-assign).
// bounding box of the rail elements, padded by 200 on x/y/z
void cSpringRailNode::updateBoundBox()
{
    sFrBoxElem60* points = (sFrBoxElem60*)Nodes;
    int n = NumNodes;
    BoundBox.MinPoint = BoundBox.MaxPoint = points[0].pos;
    for (int i = 1; i < n; i++) {
        t4Vector* point = &points[i].pos;
        if (point->x < BoundBox.MinPoint.x) {
            BoundBox.MinPoint.x = point->x;
        }
        if (point->y < BoundBox.MinPoint.y) {
            BoundBox.MinPoint.y = point->y;
        }
        if (point->z < BoundBox.MinPoint.z) {
            BoundBox.MinPoint.z = point->z;
        }
        if (point->x > BoundBox.MaxPoint.x) {
            BoundBox.MaxPoint.x = point->x;
        }
        if (point->y > BoundBox.MaxPoint.y) {
            BoundBox.MaxPoint.y = point->y;
        }
        if (point->z > BoundBox.MaxPoint.z) {
            BoundBox.MaxPoint.z = point->z;
        }
    }
    t4Vector margin;
    margin.x = 200.0f;
    margin.y = 200.0f;
    margin.z = 200.0f;
    margin.w = 0.0f;
    vu0SubFRBox(BoundBox.MinPoint, margin);
    vu0AddFRBox(BoundBox.MaxPoint, margin);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_getPosition);
#ifdef SKIP_ASM
/**
 * Sets a spring rail node's P to the current position of its mesh (cInstanceNode_buildMeshMat translation).
 *
 * @param node  rail node to update
 */
void cSpringRailNode::getPosition(tSpringRailNode& node) const
{
    sFrNodeMtx boneMat;
    cInstanceNode_buildMeshMat(getRailInstance(node.InstId), node.Mesh, &boneMat);
    t4Vector bonePos = boneMat.r[3];
    node.P = bonePos;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_updateMats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).



// PORT: hand-written MMI 4x4 transpose in place (lq/pextlw/pextuw/pcpyld/pcpyud/sq: no gcc 2.95 pattern); a port
// swaps m[i][j] and m[j][i] in plain C.
#if EE_INLINE_ASM
#else
#endif /* EE_INLINE_ASM */

static inline void set4_A0B0(t4Vector& r, float x, float y, float z, float w)
{
    r.x = x; r.y = y; r.z = z; r.w = w;
}

// Spline basis matrix for the segment from e[0] to e[1]: control points a, e[0], e[1], e[2].
static inline void updateMatSeg_A0B0(t4Matrix& out, const t4Vector& a, const tSpringRailNode* e)
{
    t4Matrix L;
    t4Vector v;
    set4_A0B0(L.row[1], a.x, e[0].P.x, e[1].P.x, e[2].P.x);
    Mat4MulVecOut(L.row[2], L.row[1], CatmullRom);
    L.row[0] = L.row[2];
    set4_A0B0(L.row[2], a.y, e[0].P.y, e[1].P.y, e[2].P.y);
    Mat4MulVecOut(L.row[3], L.row[2], CatmullRom);
    L.row[1] = L.row[3];
    set4_A0B0(L.row[3], a.z, e[0].P.z, e[1].P.z, e[2].P.z);
    Mat4MulVecOut(v, L.row[3], CatmullRom);
    L.row[2] = v;
    out.row[0] = L.row[0]; out.row[1] = L.row[1]; out.row[2] = L.row[2];
    L.row[3].x = 0.0f; L.row[3].y = 0.0f; L.row[3].z = 0.0f; L.row[3].w = 1.0f;
    out.row[3] = L.row[3];
    MMI_TRANSPOSE4(&out);
}

// Last segment: the end point e[1] is repeated as the fourth control point.
static inline void updateMatEnd_A0B0(t4Matrix& out, const t4Vector& a, const tSpringRailNode* e)
{
    t4Matrix L;
    t4Vector v;
    set4_A0B0(L.row[1], a.x, e[0].P.x, e[1].P.x, e[1].P.x);
    Mat4MulVecOut(L.row[2], L.row[1], CatmullRom);
    L.row[0] = L.row[2];
    set4_A0B0(L.row[2], a.y, e[0].P.y, e[1].P.y, e[1].P.y);
    Mat4MulVecOut(L.row[3], L.row[2], CatmullRom);
    L.row[1] = L.row[3];
    set4_A0B0(L.row[3], a.z, e[0].P.z, e[1].P.z, e[1].P.z);
    Mat4MulVecOut(v, L.row[3], CatmullRom);
    L.row[2] = v;
    out.row[0] = L.row[0]; out.row[1] = L.row[1]; out.row[2] = L.row[2];
    L.row[3].x = 0.0f; L.row[3].y = 0.0f; L.row[3].z = 0.0f; L.row[3].w = 1.0f;
    out.row[3] = L.row[3];
    MMI_TRANSPOSE4(&out);
}

/**
 * Rebuilds a spring rail's segment matrices from its node positions.
 *
 * Same scheme as cFloatRailNode_updateMats: each segment cubic comes from the surrounding four P values with basis CatmullRom,
 * repeating the end node for the first and last segments.
 *
 * @param selfv  the spring rail
 */
// PORT: hand-written MMI 4x4 transpose (MMI_TRANSPOSE4: lq/pextlw/pextuw/pcpyld/pcpyud/sq, no gcc 2.95 pattern;
// retail's registers differ per call site, so an operand asm) plus VU0 macro asm; a port replaces them with a
// plain C transpose and a C vector-matrix product.
void cSpringRailNode::updateMats()
{
    cSpringRailNode* self = this;
    int i = 1;
    updateMatSeg_A0B0(self->Mats[0], self->Nodes[0].P, &self->Nodes[0]);
    for (; i < self->NumNodes - 2; i++) {
        updateMatSeg_A0B0(self->Mats[i], self->Nodes[i - 1].P, &self->Nodes[i]);
    }
    updateMatEnd_A0B0(self->Mats[i], self->Nodes[i - 1].P, &self->Nodes[i]);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_applyForce);
#ifdef SKIP_ASM
/**
 * Turns a force at a hit point into torque on the spring rail's segments up to the hit.
 *
 * Clamps dir to length 200, then does nothing when the hit segment (+0x64) is negative. torque = clamped dir cross (hit
 * point - P[0]); each segment before the hit gets torque * |V[i]| / |arm| * TorqueScale (+0x68) added to T, the hit
 * segment gets torque * |hit - P[seg]| / |arm| * TorqueScale.
 *
 * Quirk: each loop pass also rescales a copy of the arm to |V[i]| and never uses it.
 *
 * @param node  intersect info of the hit (position, segment +0x64)
 * @param dir  force to apply
 */
void cSpringRailNode::applyForce(const tIntersectInfo& node, const t4Vector& dir)
{
    float len = Vec4Length(dir);
    t4Vector clamped;
    if (200.0f < len) {
        clamped = Vec4Scale(dir, 200.0f / len);
    } else {
        clamped = dir;
    }
    if (node.Seg < 0) {
        return;
    }
    t4Vector arm = Vec4Sub(node.Ipos, Nodes[0].P);
    t4Vector torque = Vec3Cross(clamped, arm);
    float alen = Vec4Length(arm);
    int i;
    for (i = 0; i < node.Seg; i++) {
        float* k = ((float*)&ASpring);
        t4Vector scaled = arm;
        float lv = Vec4Length(Nodes[i].V);
        Vec4ScaleInPlaceSplit(scaled, lv / Vec4Length(scaled));
        Vec4AddInPlaceSplitByValue(Nodes[i].T, Vec4Scale(Vec4Scale(torque, Vec4Length(Nodes[i].V) / alen), k[2]));
    }
    float* k = ((float*)&ASpring);
    Vec4AddInPlaceSplitByValue(Nodes[node.Seg].T,
                               Vec4Scale(Vec4Scale(torque, Vec4Length(Vec4Sub(node.Ipos, Nodes[node.Seg].P)) / alen),
                                         k[2]));
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_updateIntersectInfo);
#ifdef SKIP_ASM
/**
 * Adds the spring rail's rotational motion at the hit point to an intersect info.
 *
 * For each node from 0 to the hit segment (+0x64; none when negative) adds (hit point - P[i]) cross W[i] to the info's
 * +0x20 vector.
 *
 * @param node  intersect info of the hit
 */
void cSpringRailNode::updateIntersectInfo(tIntersectInfo& node)
{
    if (node.Seg < 0)
        return;
    for (int i = 0; i <= node.Seg; i++) {
        t4Vector cross;
        t4Vector arm = Vec4Sub(node.Ipos, Nodes[i].P);
        Vec3CrossOutCopy(cross, arm, Nodes[i].W);
        Vec4AddInPlaceSplit(node.Ivel, cross);
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_updateNodes);
#ifdef SKIP_ASM
struct sV4Slot_A8C8 {
    t4Vector v;
    sV4Slot_A8C8() {}
};

// PORT: the unit declares t4vect_Zero with another vector type; alias it here.



/**
 * Steps the spring rail's angular springs by one update and repositions its nodes.
 *
 * For each segment: torque = -O * ASpring (+0x60) - W * ADamp (+0x64) + T; O += W * dt; W += torque * dt. Then walks
 * the chain accumulating O and places P[i + 1] at P[i] + V[i] bent by the accumulated angle (normalised V + V cross
 * angle, scaled back to |V|). T of every node is cleared. dt comes from cObjectInterface_getUpdateTime.
 */
void cSpringRailNode::updateNodes()
{
    float dt = cObjectInterface_getUpdateTime();
    sV4Slot_A8C8 segTorque[8];
    for (int i = 0; i < NumNodes - 1; i++) {
        segTorque[i].v = Vec4Scale(Nodes[i].O, -ASpring);
        Vec4AddInPlaceSplit(segTorque[i].v, Vec4Scale(Nodes[i].W, -ADamp));
    }
    for (int i = 0; i < NumNodes - 1; i++) {
        Vec4AddInPlaceSplit(segTorque[i].v, Nodes[i].T);
    }
    for (int i = 0; i < NumNodes - 1; i++) {
        t4Vector angVelStep;
        angVelStep = Vec4Scale(segTorque[i].v, dt);
        Vec4AddInPlaceSplit(Nodes[i].O, Vec4Scale(Nodes[i].W, dt));
        Vec4AddInPlaceSplit(Nodes[i].W, angVelStep);
    }
    t4Vector acc = t4vect_Zero;
    for (int i = 0; i < NumNodes - 1; i++) {
        Vec4AddInPlaceSplit(acc, Nodes[i].O);
        float len = Vec4Length(Nodes[i].V);
        t4Vector segVec = Vec4Scale(Vec4Normalize(Vec4AddNoClobber(Nodes[i].V, Vec3Cross(Nodes[i].V, acc))), len);
        Nodes[i + 1].P = Vec4AddNoClobber(Nodes[i].P, segVec);
    }
    for (int i = 0; i < NumNodes; i++) {
        Nodes[i].T = t4vect_Zero;
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", cSpringRailNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a spring rail to a replay frame.
 *
 * Writes the flex-rail base (cFlexRailNode_writeToReplayFrame), ASpring/ADamp/TorqueScale (+0x60, 0xC bytes) and the NumNodes * 0x60 node
 * array (+0x70).
 *
 * @param stream  replay stream to write to
 */
void cSpringRailNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cFlexRailNode::writeToReplayFrame(stream);
    stream->write((const char*)&ASpring, 0xC);
    stream->write((const char*)Nodes, NumNodes * 0x60);
}
#endif
