#ifndef INTERSECT_BXNASH_H
#define INTERSECT_BXNASH_H

// cBXNash: the octree of the world (intersect/nash.h) with the questions the game asks it: where a shape touches the
// terrain, the objects or a rail, and how high the ground is. The game has one, cGame::BXNash. In its cells are the
// world's instances, its patches of terrain and, as typed nodes, rails, camera triggers, sounds and lights.
// Where the names come from: docs/classes/nash.md.

#include "intersect/nash.h"
#include "layout.h"

struct cAIFwdDiffCache;
struct cWorldIntersectType;
struct tInstanceRecord;
struct tIntersectInfo;
struct tIntHint;
struct tPatchRecord;

enum eSpaceNodeType {
    kSNT_Error = 0, kSNT_SplineSegment = 1, kSNT_Rail = 2, kSNT_FlexRail = 3, kSNT_CameraTrigger = 4,
    kSNT_AudioVolume = 5, kSNT_Light = 6, kSNT_FogVol = 7, kSNT_Halo = 8, kSNT_Num = 9
};

// What the lists of nash::typed hold: the type says which record follows.
struct cTypedSpaceNode : nash::Node {
    int type;       // eSpaceNodeType

    int gettype() const { return type; }
    void settype(eSpaceNodeType t) { type = t; }
};

struct cBXNash : nash::Nash {
    cAIFwdDiffCache* TheAIFwdDiffCache;     // the patches last tested, cut into triangles

    cBXNash() : TheAIFwdDiffCache(0) {}

    void initTheAIFwdDiffCache();
    void purgeTheAIFwdDiffCache();
    cAIFwdDiffCache* getfwddiffcache() { return TheAIFwdDiffCache; }

    // The hits of a shape with the terrain (patches, and the parts of objects that have a surface to ride on), up to
    // maxInt of them; how many there are.
    int terrainIntersect(cWorldIntersectType& inttype, tIntersectInfo* intInfo, int maxInt, tIntHint* hint);
    // The hit nearest to where the shape would like one (GetIdealParam); how far along it is, or -1 for none.
    float terrainIntersect(cWorldIntersectType& w, tIntersectInfo& ti, tIntHint* hint);

    // The same with the objects, but for the parts one can ride on unless includeRidable is set.
    int staticObjectIntersect(cWorldIntersectType& inttype, tIntersectInfo* intInfo, int maxInt, bool includeRidable);
    float staticObjectIntersect(cWorldIntersectType& w, tIntersectInfo& ti, bool includeRidable);

    // The nearest rail or spline within testRadius of a point, among those with one of the filter's flags.
    bool splineIntersect(const t4Vector& bpos, tIntersectInfo* intInfo, unsigned int splineFilterMask,
                         float testRadius);

    // The ground straight above or below a point, the nearest in height.
    bool getGroundHeight(const t4Vector& pos, t4Vector& ipos, t4Vector& inorm);
};

CHECK_SIZE(cTypedSpaceNode, 0xC);
CHECK_OFFSET(cBXNash, TheAIFwdDiffCache, 0xA4);
CHECK_SIZE(cBXNash, 0xA8);

#endif /* INTERSECT_BXNASH_H */
