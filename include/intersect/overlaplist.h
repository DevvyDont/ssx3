#ifndef INTERSECT_OVERLAPLIST_H
#define INTERSECT_OVERLAPLIST_H

// cOverlapList: what of the world lies in a box, so that several shapes near each other can be tested without asking
// the octree each time. Each rider has one, the light manager eight. A list that was not asked for has the count -1.
// Where the names come from: docs/classes/nash.md.

#include "intersect/bxnash.h"
#include "layout.h"

struct cOverlapList {
    cBXNash* nash;
    unsigned int deletecount;       // the octree's when the lists were made: they hold until something is deleted
    unsigned int numinstances;
    tInstanceRecord* instances[64];
    unsigned int numpatches;
    tPatchRecord* patches[64];
    unsigned int numtyped;
    cTypedSpaceNode* typed[512];

    cOverlapList(cBXNash* n) : nash(n), deletecount(0), numinstances(~0u), numpatches(~0u), numtyped(~0u) {}

    void getinstances(const tBoundBox& box);
    void gettyped(const tBoundBox& box);
    void getpatchesandinstances(const tBoundBox& box);
    void geteverything(const tBoundBox& box);

    // As cBXNash's, among what the lists hold.
    int terrainIntersect(cWorldIntersectType& inttype, tIntersectInfo* intersectinfo, int maxintersectinfo,
                         tIntHint* hint);
    float terrainIntersect(cWorldIntersectType& w, tIntersectInfo& ti, tIntHint* hint);
    int staticObjectIntersect(cWorldIntersectType& intersecttype, tIntersectInfo* intersectinfo, int maxintersectinfo,
                              bool includeridable);
    bool splineIntersect(const t4Vector& bpos, tIntersectInfo* intInfo, unsigned int splinefiltermask,
                         float testRadius);
};

CHECK_OFFSET(cOverlapList, instances, 0x00C);
CHECK_OFFSET(cOverlapList, patches, 0x110);
CHECK_OFFSET(cOverlapList, typed, 0x214);
CHECK_SIZE(cOverlapList, 0xA14);

#endif /* INTERSECT_OVERLAPLIST_H */
