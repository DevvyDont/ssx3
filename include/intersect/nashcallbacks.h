#ifndef INTERSECT_NASHCALLBACKS_H
#define INTERSECT_NASHCALLBACKS_H

// The callbacks of the queries of cBXNash and cOverlapList: each goes through the lists of a cell (intersect/nash.h).

#include "intersect/bxnash.h"
#include "intersect/intersect.h"
#include "object/flexrailnode.h"
#include "object/railmodifier.h"
#include "object/railspacenode.h"
#include "world/instancerecord.h"
#include "world/patchrecord.h"
#include "world/worldrecords.h"

// cOverlapList's: what overlaps the box goes into a list. Nothing stops at the maximum: retail only asserted it.

struct OverlapInstancesCallback {
    tInstanceRecord** instances;
    unsigned int& number;
    unsigned int maximum;
    const tBoundBox& box;

    OverlapInstancesCallback(const tBoundBox& b, tInstanceRecord** i, unsigned int& n, unsigned int m)
        : instances(i), number(n), maximum(m), box(b)
    {
        number = 0;
    }

    void operator()(const nash::Cell& cell) const;
};

struct OverlapPatchesCallback {
    tPatchRecord** patches;
    unsigned int& number;
    unsigned int maximum;
    const tBoundBox& box;

    OverlapPatchesCallback(const tBoundBox& b, tPatchRecord** p, unsigned int& n, unsigned int m)
        : patches(p), number(n), maximum(m), box(b)
    {
        number = 0;
    }

    void operator()(const nash::Cell& cell) const
    {
        for (nash::Node* node = cell.getinsidehead(nash::patch); node; node = node->getnextnode()) {
            tPatchRecord* patch = (tPatchRecord*)node;
            if (box.isOverlaping(as3Vector(patch->m_fvMin), as3Vector(patch->m_fvMax))) patches[number++] = patch;
        }
    }
};

// Typed nodes have no box of their own: all of the cell's go into the list.
struct OverlapTypedCallback {
    cTypedSpaceNode** typed;
    unsigned int& number;
    unsigned int maximum;
    const tBoundBox& box;

    OverlapTypedCallback(const tBoundBox& b, cTypedSpaceNode** t, unsigned int& n, unsigned int m)
        : typed(t), number(n), maximum(m), box(b)
    {
        number = 0;
    }

    void operator()(const nash::Cell& cell) const
    {
        for (nash::Node* node = cell.getinsidehead(nash::typed); node; node = node->getnextnode())
            typed[number++] = (cTypedSpaceNode*)node;
    }
};

struct OverlapPatchesAndInstancesCallback {
    OverlapInstancesCallback instancecallback;
    OverlapPatchesCallback patchescallback;

    OverlapPatchesAndInstancesCallback(const tBoundBox& b, tInstanceRecord** i, unsigned int& ni, unsigned int mi,
                                       tPatchRecord** p, unsigned int& np, unsigned int mp)
        : instancecallback(b, i, ni, mi), patchescallback(b, p, np, mp)
    {
    }

    void operator()(const nash::Cell& cell) const
    {
        instancecallback(cell);
        patchescallback(cell);
    }
};

struct OverlapEverythingCallback {
    OverlapInstancesCallback instancecallback;
    OverlapPatchesCallback patchescallback;
    OverlapTypedCallback typedcallback;

    OverlapEverythingCallback(const tBoundBox& b, tInstanceRecord** i, unsigned int& ni, unsigned int mi,
                              tPatchRecord** p, unsigned int& np, unsigned int mp, cTypedSpaceNode** t,
                              unsigned int& nt, unsigned int mt)
        : instancecallback(b, i, ni, mi), patchescallback(b, p, np, mp), typedcallback(b, t, nt, mt)
    {
    }

    void operator()(const nash::Cell& cell) const
    {
        instancecallback(cell);
        patchescallback(cell);
        typedcallback(cell);
    }
};

// cBXNash's.

struct TerrainCallback {
    cWorldIntersectType& intersecttype;
    tIntersectInfo* intersectinfo;
    int maxintersectinfo;
    int& numintersectinfo;
    tIntHint* hint;
    cAIFwdDiffCache* fwddiffcache;

    TerrainCallback(cWorldIntersectType& it, tIntersectInfo* ii, int m, int& n, tIntHint* h, cAIFwdDiffCache* f)
        : intersecttype(it), intersectinfo(ii), maxintersectinfo(m), numintersectinfo(n), hint(h), fwddiffcache(f)
    {
        numintersectinfo = 0;
    }

    void operator()(const nash::Cell& cell) const
    {
        nash::Node* node;
        for (node = cell.getinsidehead(nash::patch); node; node = node->getnextnode())
            intersectpatch((tPatchRecord*)node);
        for (node = cell.getinsidehead(nash::instance); node; node = node->getnextnode())
            intersectinstance((tInstanceRecord*)node);
    }

    void intersectpatch(tPatchRecord* patch) const;
    void intersectinstance(tInstanceRecord* inst) const;
};

struct StaticObjectCallback {
    cWorldIntersectType& intersecttype;
    tIntersectInfo* intersectinfo;
    int maxintersectinfo;
    int& numintersectinfo;
    bool includeridable;

    StaticObjectCallback(cWorldIntersectType& it, tIntersectInfo* ii, int m, int& n, bool r)
        : intersecttype(it), intersectinfo(ii), maxintersectinfo(m), numintersectinfo(n), includeridable(r)
    {
        numintersectinfo = 0;
    }

    void operator()(const nash::Cell& cell) const
    {
        for (nash::Node* node = cell.getinsidehead(nash::instance); node; node = node->getnextnode())
            intersectinstance((tInstanceRecord*)node);
    }

    void intersectinstance(tInstanceRecord* inst) const;
};

// Rails and splines' segments; a rail does not use the box (EA passes its low corner twice).
struct SplineCallback {
    const t4Vector& intersectpos;
    tIntersectInfo* intersectinfo;
    unsigned int splinefiltermask;
    bool& hit;
    float& intersectdist;
    const tBoundBox& box;

    SplineCallback(const t4Vector& p, tIntersectInfo* ii, unsigned int mask, bool& h, float& d, const tBoundBox& b)
        : intersectpos(p), intersectinfo(ii), splinefiltermask(mask), hit(h), intersectdist(d), box(b)
    {
        intersectdist = 0.0f;
        hit = false;
    }

    void operator()(const nash::Cell& cell) const
    {
        for (nash::Node* node = cell.getinsidehead(nash::typed); node; node = node->getnextnode()) {
            cTypedSpaceNode* tnode = (cTypedSpaceNode*)node;
            if (tnode->gettype() == kSNT_Rail) {
                ((cRailSpaceNode*)tnode)->Rail->splineIntersect(box.MinPoint, box.MinPoint, intersectpos,
                                                                splinefiltermask, hit, intersectdist, intersectinfo);
            } else if (tnode->gettype() == kSNT_FlexRail) {
                ((cFlexRailSpaceNode*)tnode)->FlexNode->splineIntersect(box.MinPoint, box.MinPoint, intersectpos,
                                                                        splinefiltermask, hit, intersectdist,
                                                                        intersectinfo);
            } else if (tnode->gettype() == kSNT_SplineSegment) {
                tSplineSegmentRecord* segment = (tSplineSegmentRecord*)tnode;
                if (segment->m_Parent->m_iFlags & splinefiltermask) {
                    intersect::staticSplineSegmentIntersect(segment, box, intersectpos, hit, intersectdist,
                                                            intersectinfo);
                }
            }
        }
    }
};

// The shape of getGroundHeight's query: a line straight up and down, which crosses a cell or misses it.
struct VerticalLineProximityTest {
    const t4Vector& position;

    VerticalLineProximityTest(const t4Vector& p) : position(p) {}

    nash::ProximityResult operator()(const nash::CellKey& key) const
    {
        float cellsize = ipow2f(key.level);
        if (position.x < (key.x - 0.2f) * cellsize) return nash::outside;
        if ((key.x + 1 + 0.2f) * cellsize < position.x) return nash::outside;
        if (position.y < (key.y - 0.2f) * cellsize) return nash::outside;
        if ((key.y + 1 + 0.2f) * cellsize < position.y) return nash::outside;
        return nash::crossing;
    }
};

CHECK_SIZE(TerrainCallback, 0x18);
HOST_OWN_LAYOUT(StaticObjectCallback);      // its bool is a word on the PS2
CHECK_SIZE(StaticObjectCallback, 0x14);
CHECK_SIZE(SplineCallback, 0x18);

#endif /* INTERSECT_NASHCALLBACKS_H */
