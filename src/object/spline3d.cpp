#include "vtable.h"
#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "world/instancerecord.h"
#include "object/animframe.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "bx/math3d.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/spline3d.h"
#include "object/conveyornode.h"
#include "object/counternode.h"
#include "object/debouncenode.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "replay/bxreplayframe.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "object/effectmodifier.h"
#include "world/wctag.h"
#include "util/objectinterface.h"

#ifdef SKIP_ASM
#endif

//100%
INCLUDE_ASM("object/spline3d", cSplineSegment_getPos);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (matrix * vector).
static inline t4Vector debMtxApply(const tf4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector out;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf8, %1\n"
        "lqc2      $vf4, 0x0(%2)\n"
        "lqc2      $vf5, 0x10(%2)\n"
        "lqc2      $vf6, 0x20(%2)\n"
        "lqc2      $vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        ".set pop\n"
        : "=m"(out)
        : "m"(v), "r"(m)
        : "memory");
    return out;
#else
    t4Vector out;
    out.x = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    out.y = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    out.z = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    out.w = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

/**
 * Evaluates one spline segment at a distance along the spline: position, direction and the direction's change.
 *
 * The distance is made relative to the segment's start (m_fDistance) and mapped to the curve parameter u by the cubic
 * m_fvInv (u = ((c0 d + c1) d + c2) d + c3; du is its derivative). With the 4x4 basis matrix m_fmBasisMat (B):
 * @p pos = B (u^3, u^2, u, 1), @p vel = B (3u^2, 2u, 1, 0) and @p acc = B (6u, 2, 0, 0) * du. On Tour asserts the
 * distance lies within the segment and the position within +-5e6; retail does not.
 *
 * @param dist    the distance along the spline (On Tour dist)
 * @param pos  receives the position
 * @param vel  receives the direction (the derivative with respect to u, not normalised)
 * @param acc  receives the direction's derivative with respect to the distance (On Tour dDir)
 */
void cSplineSegment::getPos(float dist, t4Vector& pos, t4Vector& vel, t4Vector& acc) const
{
    dist -= m_fDistance;
    float splineParam = ((m_fvInv.m[0] * dist + m_fvInv.m[1]) * dist + m_fvInv.m[2]) * dist + m_fvInv.m[3];
    float du = (m_fvInv.m[0] * (dist * 3.0f) + m_fvInv.m[1] * 2.0f) * dist + m_fvInv.m[2];
    t4Vector secondDeriv;
    secondDeriv.x = splineParam * 6.0f;
    secondDeriv.y = 2.0f;
    secondDeriv.z = 0.0f;
    secondDeriv.w = 0.0f;
    acc = Vec4ScaleNoReorder(debMtxApply(&m_fmBasisMat, secondDeriv), du);
    t4Vector powerBasis;
    powerBasis.x = splineParam * splineParam * splineParam;
    powerBasis.y = splineParam * splineParam;
    powerBasis.z = splineParam;
    powerBasis.w = 1.0f;
    pos = debMtxApply(&m_fmBasisMat, powerBasis);
    t4Vector firstDeriv;
    firstDeriv.x = splineParam * splineParam * 3.0f;
    firstDeriv.y = splineParam * 2.0f;
    firstDeriv.z = 1.0f;
    firstDeriv.w = 0.0f;
    vel = debMtxApply(&m_fmBasisMat, firstDeriv);
}
#endif

//100%
INCLUDE_ASM("object/spline3d", cSpline_init);
#ifdef SKIP_ASM
struct cSpline;


// A world-cache slot's record: the slot keeps its address >> 2.
static inline tSplineRecord* refToSpline(unsigned int p)
{
    return (tSplineRecord*)(p << 2);
}

// The spline record that resource id @p id names (world cache type 8: a section's cache table keeps each record as
// its address >> 2), or 0 when its section is not loaded or its slot is empty. EA's inline world-cache lookup.
static inline tSplineRecord* splineRecord(const unsigned int& id)
{
    cWorldCacheTable* table = ((cWorld*)cObjectInterface_getWorld())->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (table != 0) {
        unsigned int p = table->m_pCacheTable[8].m_pDataTag[id >> 8].m_bfuiMemLoc;
        if (p != 0) {
            return refToSpline(p);
        }
    }
    return 0;
}


/**
 * Points a spline at a spline record and measures it.
 *
 * Sets SplineId to id, Seg to the record's first segment (+0x24), SegIndex to 0 and Length to cSpline_calcLength().
 *
 * @param id  resource id of the spline (low 8 bits: resource set, >> 8: index)
 */
void cSpline::init(unsigned int id)
{
    SplineId = id;
    tSplineRecord* spline = splineRecord(SplineId);
    Seg = spline->m_HeaderSeg;
    SegIndex = 0;
    Length = calcLength();
}
#endif

//100%
INCLUDE_ASM("object/spline3d", cSpline_getPos);
#ifdef SKIP_ASM
/**
 * Evaluates the spline at a distance: position, direction and the direction's change, wrapping around its length.
 *
 * The distance is wrapped into [0, Length) (Length +0xC; the floor uses an FPU truncate, then one step down for
 * negatives). The current segment (Seg +0x8, its index +0x4) is stepped back through prev (+0x60) while the distance
 * is before its start (+0x84), then forward through next (+0x64) while the next one starts at or before it; the
 * found segment stays current for the next call. The result comes from cSplineSegment_getPos on that segment.
 *
 * @param distance    the distance along the spline (On Tour distance)
 * @param pos  receives the position
 * @param vel  receives the direction
 * @param acc  receives the direction's derivative (On Tour dDir)
 */
void cSpline::getPos(float distance, t4Vector& pos, t4Vector& vel, t4Vector& acc)
{
    float len = Length;
    float laps = distance / len;
    float wholeLaps = TruncF(laps);
    if (laps < wholeLaps) {
        wholeLaps -= 1.0f;
    }
    distance -= wholeLaps * len;
    while (distance < Seg->m_fDistance && Seg->m_PrevSeg != 0) {
        tSplineSegmentRecord* prev = Seg->m_PrevSeg;
        SegIndex--;
        Seg = prev;
    }
    tSplineSegmentRecord* next = Seg->m_NextSeg;
    while (next != 0 && next->m_fDistance <= distance) {
        tSplineSegmentRecord* following = Seg->m_NextSeg;
        SegIndex++;
        Seg = following;
        next = Seg->m_NextSeg;
    }
    static_cast<cSplineSegment*>(Seg)->getPos(distance, pos, vel, acc);
}
#endif

//100%
INCLUDE_ASM("object/spline3d", cSpline_isVisible);
#ifdef SKIP_ASM
/**
 * Returns whether a spline's bounding box survives view culling.
 *
 * Builds the min/max corners from the spline record's box (+0x4..+0x18, w = 1) and asks graphics-manager slot 93 to
 * cull them against the view matrix from slot 43.
 *
 * @return true unless the cull test returns GM_CLIPCODE_OUTSIDE
 */
bool cSpline::isVisible()
{
    tSplineRecord* spline = splineRecord(SplineId);
    t4Vector box[2];
    box[0].x = spline->m_fvMin.m[0];
    box[0].y = spline->m_fvMin.m[1];
    box[0].z = spline->m_fvMin.m[2];
    box[0].w = 1.0f;
    box[1].x = spline->m_fvMax.m[0];
    box[1].y = spline->m_fvMax.m[1];
    box[1].z = spline->m_fvMax.m[2];
    box[1].w = 1.0f;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    int res = gfx->ClipBoundBox(box[0], box[1], gfx->GetNetMatrix());
    return res != GM_CLIPCODE_OUTSIDE;
}
#endif

//100%
INCLUDE_ASM("object/spline3d", cSpline_draw);
#ifdef SKIP_ASM
// A spline segment's basis matrix (plain floats in the record) as the t4Matrix RenderSpline takes.
static inline t4Matrix AsT4Matrix(const tf4Matrix& f)
{
    t4Matrix m;
    for (int r = 0; r < 4; r++) {
        m.row[r].x = f.m[r][0];
        m.row[r].y = f.m[r][1];
        m.row[r].z = f.m[r][2];
        m.row[r].w = f.m[r][3];
    }
    return m;
}

class cWorld00345430 {
public:
    char pad[0x10D8];
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void RenderSpline(void* a, const tARGB* b, int c);
};

/**
 * Draws a spline's visible segments as debug lines in one colour.
 *
 * Sets the current draw state's texture id to none and the mode bits (2-6 of word 1) to 1, then walks the segment
 * list of Seg's spline (+0x68: count +0x20, first +0x24, next +0x64) and, for each segment that
 * cSplineSegment_isVisible reports visible, draws it with the graphics manager's RenderSpline (slot 75): the segment's
 * basis matrix (+0x10), the colour and 10 points.
 *
 * @param lineColour  address of the colour to draw with (cSplineModifier passes its +0x20)
 */
void cSpline::draw(const tARGB& lineColour)
{
    cPS2GraphicsMan* w = cGraphicsMan_TheGraphicsMan;
    tSplineRecord* list = (tSplineRecord*)Seg->m_Parent;
    int n = list->m_iNumSegments;
    tSplineSegmentRecord* node = list->m_HeaderSeg;
    w->m_pCurrentDrawState->m_textureState.m_texid[0] = sTextureState::kNoTexture;
    w->m_pCurrentDrawState->m_bitGroups[1] = ((int)w->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 4;
    int i;
    for (i = 0; i < n; i++) {
        if (static_cast<cSplineSegment*>(node)->isVisible()) {
#if RETAIL_VTABLES
            ((cWorld00345430*)w)->RenderSpline(&node->m_fmBasisMat, &lineColour, 10);
#else
            w->RenderSpline(AsT4Matrix(node->m_fmBasisMat), lineColour, 10);
#endif /* RETAIL_VTABLES */
        }
        node = (tSplineSegmentRecord*)node->m_NextSeg;
    }
}
#endif

struct sSplinePoint {
    char pad_0x00[0xC];
    float m_fLength;
    char pad_0x10[0x64 - 0x10];
    sSplinePoint* m_NextSeg; // 0x64
    char pad_0x68[0x84 - 0x68];
    float m_fDistance;
};

struct sSplineHeader {
    char pad_0x00[0x20];
    int numPoints; // 0x20
    sSplinePoint* first; // 0x24
};

//100%
INCLUDE_ASM("object/spline3d", cSpline_calcLength__FP7cSpline);
#ifdef SKIP_ASM
/**
 * Returns the spline's total length, read from its last segment.
 *
 * Follows the next links from the first segment to the last one (numPoints - 1 steps) and adds that segment's
 * floats at 0x84 and 0xC (probably the distance to the segment's start and the segment's own length).
 *
 * @return the spline's length
 */
float cSpline::calcLength()
{
    sSplineHeader* header = ((sSplineHeader*)(Seg)->m_Parent);
    sSplinePoint* cur = header->first;
    for (int i = 1; i < header->numPoints; i++) {
        cur = cur->m_NextSeg;
    }
    return cur->m_fDistance + cur->m_fLength;
}
#endif

//100%
INCLUDE_ASM("object/spline3d", cSpline_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the spline's first 8 bytes to a replay frame through the stream's write virtual (slot 1).
 *
 * @param obj  replay stream to write to
 */
void cSpline::writeToReplayFrame(cBxReplayFrame* obj)
{
    obj->write((const char*)this, 8);
}
#endif

//100%
INCLUDE_ASM("object/spline3d", cSpline_readFromReplayFrame);
#ifdef SKIP_ASM
struct sTrackNode5570 {
    char pad_0x0[0x24];
    tSplineSegmentRecord* node;      // 0x24
};

struct sTrackSet5570 {
    char pad_0x0[0x44];
    unsigned int* refs;     // 0x44, (node >> 2) << 8 | low byte
};

struct sTrackWorld5570 {
    char pad_0x0[0x8];
    sTrackSet5570** sets;   // 0x8
};


static inline sTrackNode5570* refToNode5570(unsigned int p)
{
    return (sTrackNode5570*)(p << 2);
}

struct sTrackRef5570 {
    unsigned int id;

    sTrackNode5570* get()
    {
        sTrackSet5570* set = (*(sTrackWorld5570**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set != 0) {
            unsigned int p = WC_TAG_LOC(set->refs[id >> 8]);
            if (p != 0) {
                return refToNode5570(p);
            }
        }
        return 0;
    }
};


/**
 * Restores a spline follower from a replay frame: re-finds its current node by index and recomputes its
 * length.
 *
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
void cSpline::readFromReplayFrame(cBxReplayFrame* stream)
{
    stream->read((char*)this, 8);
    Seg = (tSplineSegmentRecord*)(*(sTrackRef5570*)&SplineId).get()->node;
    for (int i = 0; i < SegIndex; i++) {
        Seg = Seg->m_NextSeg;
    }
    Length = calcLength();
}
#endif

//100%
INCLUDE_ASM("object/spline3d", cSplineSegment_isVisible);
#ifdef SKIP_ASM
// A t4Vector built from its four components.
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW(const float& a, const float& b, const float& c, const float& d) { x = a; y = b; z = c; w = d; }
};

/**
 * Returns whether a spline segment's bounding box is not culled by the graphics manager's box test.
 *
 * Builds the box corners (x, y, z, 1) from the segment's m_fvMin (+0x6C) and m_fvMax (+0x78), gets the current view
 * matrix from the graphics manager's GetNetMatrix (slot 43) and passes all three to its ClipBoundBox (slot 93). The
 * result is true unless that test returns GM_CLIPCODE_OUTSIDE (the box is outside the view), the same test as
 * cSpline_isVisible. cSpline_draw draws only the segments for which this returns true.
 *
 * @return true when the box is (at least partly) in view, false when the test culls it
 */
bool cSplineSegment::isVisible() const
{
    cPS2GraphicsMan* w = cGraphicsMan_TheGraphicsMan;
    return w->ClipBoundBox(t4VectorXYZW(m_fvMin.m[0], m_fvMin.m[1], m_fvMin.m[2], 1.0f),
                           t4VectorXYZW(m_fvMax.m[0], m_fvMax.m[1], m_fvMax.m[2], 1.0f),
                           w->GetNetMatrix()) != GM_CLIPCODE_OUTSIDE;
}
#endif
