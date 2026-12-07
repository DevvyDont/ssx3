#include "common.h"
#include "world/wctag.h"
#include "world/worldrecords.h"
#include "vtable.h"
#include "object/spline3d.h"
#include "render/ps2graphicsman.h"
#include "replay/bxreplayframe.h"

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

extern "C" sTrackWorld5570** cObjectInterface_getWorld();

static inline sTrackNode5570* refToNode5570(unsigned int p)
{
    return (sTrackNode5570*)(p << 2);
}

struct sTrackRef5570 {
    unsigned int id;

    sTrackNode5570* get()
    {
        sTrackSet5570* set = (*cObjectInterface_getWorld())->sets[id & 0xFF];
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

struct sVEnt_5638 {
    short delta;
    short index;
    int (*fn)(void*, const t4Vector&, const t4Vector&, const t4Matrix&);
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
#if RETAIL_VTABLES
    sVEnt_5638* vt = (sVEnt_5638*)VPTR_OF(cGraphicsMan, w);
    return vt[93].fn(vthis(w, vt[93]), t4VectorXYZW(m_fvMin.m[0], m_fvMin.m[1], m_fvMin.m[2], 1.0f),
                  t4VectorXYZW(m_fvMax.m[0], m_fvMax.m[1], m_fvMax.m[2], 1.0f),
                  w->GetNetMatrix()) != GM_CLIPCODE_OUTSIDE;
#else
    return w->ClipBoundBox(t4VectorXYZW(m_fvMin.m[0], m_fvMin.m[1], m_fvMin.m[2], 1.0f),
                           t4VectorXYZW(m_fvMax.m[0], m_fvMax.m[1], m_fvMax.m[2], 1.0f),
                           w->GetNetMatrix()) != GM_CLIPCODE_OUTSIDE;
#endif /* RETAIL_VTABLES */
}
#endif

