#include "common.h"
#include "bx/math3d.h"
#include "intersect/aifwddiff.h"
#include "intersect/intersect.h"
#include "intersect/intersectinfo.h"
#include "intersect/overlaplist.h"
#include "intersect/nashcallbacks.h"
#include "intersect/worldinttypes.h"
#include "object/flexrailnode.h"
#include "object/instancenode.h"
#include "object/railmodifier.h"
#include "object/railspacenode.h"
#include "world/instancerecord.h"
#include "world/patchrecord.h"
#include "world/worldrecords.h"

//100%
INCLUDE_ASM("intersect/overlaplist", __cl__C24OverlapInstancesCallbackRCQ24nash4Cell);
#ifdef SKIP_ASM
void OverlapInstancesCallback::operator()(const nash::Cell& cell) const
{
    for (nash::Node* node = cell.getinsidehead(nash::instance); node; node = node->getnextnode()) {
        tInstanceRecord* inst = (tInstanceRecord*)node;
        if (inst->m_iFlags & tInstanceRecord::kBoxInRecord) {
            if (box.isOverlaping(as3Vector(inst->m_fvMin), as3Vector(inst->m_fvMax))) instances[number++] = inst;
        } else if (inst->m_iFlags & tInstanceRecord::kBoxFromNode) {
            if (inst->m_pActiveNode->hasBoundBox() && box.isOverlaping(*inst->m_pActiveNode->getBoundBox()))
                instances[number++] = inst;
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", getinstances__12cOverlapListRC9tBoundBox);
#ifdef SKIP_ASM
void cOverlapList::getinstances(const tBoundBox& box)
{
    deletecount = nash->getdeletecount();
    nash->intersect(OverlapInstancesCallback(box, instances, numinstances, 64), box);
    numpatches = ~0u;
    numtyped = ~0u;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", gettyped__12cOverlapListRC9tBoundBox);
#ifdef SKIP_ASM
void cOverlapList::gettyped(const tBoundBox& box)
{
    deletecount = nash->getdeletecount();
    nash->intersect(OverlapTypedCallback(box, typed, numtyped, 512), box);
    numpatches = ~0u;
    numinstances = ~0u;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", getpatchesandinstances__12cOverlapListRC9tBoundBox);
#ifdef SKIP_ASM
void cOverlapList::getpatchesandinstances(const tBoundBox& box)
{
    deletecount = nash->getdeletecount();
    nash->intersect(OverlapPatchesAndInstancesCallback(box, instances, numinstances, 64, patches, numpatches, 64), box);
    numtyped = ~0u;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", geteverything__12cOverlapListRC9tBoundBox);
#ifdef SKIP_ASM
void cOverlapList::geteverything(const tBoundBox& box)
{
    deletecount = nash->getdeletecount();
    nash->intersect(OverlapEverythingCallback(box, instances, numinstances, 64, patches, numpatches, 64, typed,
                                              numtyped, 512), box);
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", terrainIntersect__12cOverlapListR19cWorldIntersectTypeP14tIntersectInfoiP8tIntHint);
#ifdef SKIP_ASM
int cOverlapList::terrainIntersect(cWorldIntersectType& inttype, tIntersectInfo* intersectinfo, int maxintersectinfo,
                                   tIntHint* hint)
{
    int numintersectinfo = 0;
    for (unsigned int i = 0; i < numpatches; i++) {
        tPatchRecord* patch = patches[i];
        if ((patch->m_sSurfaceFlags & tPatchRecord::kCollideFlags) != tPatchRecord::kCollideFlags) continue;
        if (!inttype.IsInBox(as3Vector(patch->m_fvMin), as3Vector(patch->m_fvMax))) continue;
        float param;
        t2Vector uv;
        t4Vector tmpPos;
        t4Vector tmpNorm;
        tAIFwdDiff* pFwdDiff;
        nash->getfwddiffcache()->GetFwdDiff(*patch, &pFwdDiff);
        if (!inttype.IsPatchInt(patch, pFwdDiff, tmpPos, tmpNorm, param, uv, hint)) continue;
#ifdef HOST
        if (numintersectinfo >= maxintersectinfo) {     // the hit-array guard (worldinttypes.h)
            HostHitArrayFull("cOverlapList_terrainIntersect", maxintersectinfo);
            break;
        }
#endif /* HOST */
        intersectinfo[numintersectinfo].Init();
        intersectinfo[numintersectinfo].Ipos = tmpPos;
        intersectinfo[numintersectinfo].Inorm = tmpNorm;
        intersectinfo[numintersectinfo].Stype = patch->m_sSurfaceType;
        intersectinfo[numintersectinfo].Patch = patch;
        intersectinfo[numintersectinfo].Iparam = param;
        intersectinfo[numintersectinfo].u = uv.x;
        intersectinfo[numintersectinfo].v = uv.y;
        numintersectinfo++;
    }
    for (unsigned int i = 0; i < numinstances; i++) {
        tInstanceRecord* inst = instances[i];
        if (!inst->m_pCollideRecord) continue;
        if (inst->m_iFlags & tInstanceRecord::kBoxInRecord) {
            if (inttype.IsInBox(as3Vector(inst->m_fvMin), as3Vector(inst->m_fvMax))) {
                numintersectinfo += intersect::instanceIntersect(inttype, inst, &intersectinfo[numintersectinfo],
                                                                 maxintersectinfo - numintersectinfo,
                                                                 kIntersect_Ridable);
            }
        } else if (inst->m_iFlags & tInstanceRecord::kBoxFromNode) {
            if (inst->m_pActiveNode && inst->m_pActiveNode->hasBoundBox()) {
                const tBoundBox* bb = inst->m_pActiveNode->getBoundBox();
                if (inttype.IsInBox(bb->MinPoint, bb->MaxPoint)) {
                    numintersectinfo += intersect::instanceIntersect(inttype, inst, &intersectinfo[numintersectinfo],
                                                                     maxintersectinfo - numintersectinfo,
                                                                     kIntersect_Ridable);
                }
            }
        }
    }
    return numintersectinfo;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", terrainIntersect__12cOverlapListR19cWorldIntersectTypeR14tIntersectInfoP8tIntHint);
#ifdef SKIP_ASM
float cOverlapList::terrainIntersect(cWorldIntersectType& w, tIntersectInfo& ti, tIntHint* hint)
{
    tIntersectInfo ii[64];
    int num = terrainIntersect(w, ii, 64, hint);
    if (num == 0) return -1.0f;
    int bestI = 0;
    float idealParam = w.GetIdealParam();
    float bestParam = AbsF(ii[0].Iparam - idealParam);
    for (int i = 1; i < num; i++) {
        float dParam = AbsF(ii[i].Iparam - idealParam);
        if (dParam < bestParam) {
            bestI = i;
            bestParam = dParam;
        } else if (dParam == bestParam && orderIntersectInfo(ii[i], ii[bestI])) {
            bestI = i;
        }
    }
    ti = ii[bestI];
    return ti.Iparam;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", staticObjectIntersect__12cOverlapListR19cWorldIntersectTypeP14tIntersectInfoib);
#ifdef SKIP_ASM
int cOverlapList::staticObjectIntersect(cWorldIntersectType& intersecttype, tIntersectInfo* intersectinfo,
                                        int maxintersectinfo, bool includeridable)
{
    int numintersectinfo = 0;
    int flags = kIntersect_Solid;
    if (includeridable) flags = kIntersect_Ridable;
    for (unsigned int i = 0; i < numinstances; i++) {
        tInstanceRecord* inst = instances[i];
        if (inst->m_iFlags & tInstanceRecord::kBoxInRecord) {
            if (intersecttype.IsInBox(as3Vector(inst->m_fvMin), as3Vector(inst->m_fvMax))) {
                numintersectinfo += intersect::instanceIntersect(intersecttype, inst, &intersectinfo[numintersectinfo],
                                                                 maxintersectinfo - numintersectinfo, flags);
            }
        } else if (inst->m_iFlags & tInstanceRecord::kBoxFromNode) {
            if (inst->m_pActiveNode->hasBoundBox()) {
                const tBoundBox* bb = inst->m_pActiveNode->getBoundBox();
                if (intersecttype.IsInBox(bb->MinPoint, bb->MaxPoint)) {
                    numintersectinfo += intersect::instanceIntersect(intersecttype, inst,
                                                                     &intersectinfo[numintersectinfo],
                                                                     maxintersectinfo - numintersectinfo, flags);
                }
            }
        }
    }
    return numintersectinfo;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", splineIntersect__12cOverlapListRC8t4VectorP14tIntersectInfoUif);
#ifdef SKIP_ASM
bool cOverlapList::splineIntersect(const t4Vector& bpos, tIntersectInfo* intInfo, unsigned int splinefiltermask,
                                   float testRadius)
{
    bool hit = false;
    float intersectdist = 0.0f;
    tBoundBox box(bpos, bpos);
    box.expand(testRadius);
    for (unsigned int i = 0; i < numtyped; i++) {
        cTypedSpaceNode* tnode = typed[i];
        if (tnode->gettype() == kSNT_Rail) {
            ((cRailSpaceNode*)tnode)->Rail->splineIntersect(box.MinPoint, box.MinPoint, bpos, splinefiltermask, hit,
                                                            intersectdist, intInfo);
        } else if (tnode->gettype() == kSNT_FlexRail) {
            ((cFlexRailSpaceNode*)tnode)->FlexNode->splineIntersect(box.MinPoint, box.MinPoint, bpos, splinefiltermask,
                                                                    hit, intersectdist, intInfo);
        } else if (tnode->gettype() == kSNT_SplineSegment) {
            tSplineSegmentRecord* segment = (tSplineSegmentRecord*)tnode;
            if (segment->m_Parent->m_iFlags & splinefiltermask)
                intersect::staticSplineSegmentIntersect(segment, box, bpos, hit, intersectdist, intInfo);
        }
    }
    return hit;
}
#endif
