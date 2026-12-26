#include "common.h"
#include "bx/bxutil.h"
#include "minmax.h"
#include "bx/math3d.h"
#include "bx/matrixvu.h"
#include "bx/memnew.h"
#include "ai/surfacetype.h"
#include "intersect/aifwddiff.h"
#include "intersect/bxnash.h"
#include "intersect/intersect.h"
#include "intersect/intersectinfo.h"
#include "intersect/nashcallbacks.h"
#include "intersect/worldinttypes.h"
#include "intersect/worldline.h"
#include "object/instancenode.h"
#include "world/instancerecord.h"
#include "world/patchrecord.h"
#include "world/world.h"
#include "world/worldrecords.h"

//100%
INCLUDE_ASM("intersect/intersect", initTheAIFwdDiffCache__7cBXNash);
#ifdef SKIP_ASM
void cBXNash::initTheAIFwdDiffCache()
{
    TheAIFwdDiffCache = new ("AIFwdDiffCache", 0, 0) cAIFwdDiffCache;
    TheAIFwdDiffCache->Init(40);
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", purgeTheAIFwdDiffCache__7cBXNash);
#ifdef SKIP_ASM
void cBXNash::purgeTheAIFwdDiffCache()
{
    delete TheAIFwdDiffCache;
    TheAIFwdDiffCache = 0;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", instanceIntersect__9intersectR19cWorldIntersectTypeP15tInstanceRecordP14tIntersectInfoii);
#ifdef SKIP_ASM
// A mesh's matrix in the world: under its parent's, its offset scaled as the object is.
static inline t4MatrixVU animscalemult(const t4MatrixVU& parent, const t4MatrixVU& mesh, const t4Vector& scale)
{
    t4MatrixVU scaled;
    scaled.row[0] = mesh.getXAxis();
    scaled.row[1] = mesh.getYAxis();
    scaled.row[2] = mesh.getZAxis();
    scaled.row[3] = mesh.getOffset().scale(scale);
    t4MatrixVU result;
    Mat4MulVolatile(&result, &parent, &scaled);
    return result;
}

int intersect::instanceIntersect(cWorldIntersectType& w, tInstanceRecord* inst, tIntersectInfo* intInfo, int num,
                                 int flags)
{
    if (inst->m_pActiveNode && inst->m_pActiveNode->hasIntersect())
        return inst->m_pActiveNode->intersect(w, intInfo, num, flags);

    const int method = inst->m_pCollideRecord->Method;
    if (method != CR_SphereTree && method != CR_Polygon && method != CR_Box) return 0;

    cInstanceNode* activeNode = inst->m_pActiveNode;
    t4MatrixVU mats[24];
    const t4Matrix* instMat = &as4Matrix(inst->m_fmTransform);
    bool buildAnimMats = true;
    const t4Matrix* animMats = mats;
    if (activeNode) {
        if (activeNode->hasAnimMats()) {
            buildAnimMats = false;
            animMats = activeNode->getInstAnimMats(inst);
        } else {
            instMat = activeNode->getRootTransform1(inst);
        }
    }
    tModelRecord* pModel = inst->m_Model;
    tMeshHeirarchyRecord* pMeshList = pModel->m_MeshHeirarchy;
    t4Vector scaleVector(inst->m_fScale, inst->m_fScale, inst->m_fScale, 1.0f);
    int idx = 0;
    const t4Matrix* meshMat = animMats;
    for (int i = 0, mg = 0; i < pModel->m_iNumMeshes; i++, pMeshList++, meshMat++) {
        if (buildAnimMats) {
            if (pMeshList->m_iParentID != tMeshHeirarchyRecord::kNoParent) {
                mats[i] = animscalemult(mats[pMeshList->m_iParentID], *(const t4MatrixVU*)pMeshList->m_pMeshMatrix,
                                        scaleVector);
            } else {
                mats[i] = animscalemult(*(const t4MatrixVU*)instMat,
                                        *(const t4MatrixVU*)pMeshList->m_pMeshMatrix, scaleVector);
            }
        }
        if (!pMeshList->m_Mesh) continue;
        if (flags == kIntersect_Ridable) {
            if (inst->m_pCollideRecord->meshCollide(i)->Stype == eST_Undefined) {
                if (method != CR_Box) mg++;
                continue;
            }
        } else if (flags == kIntersect_Solid) {
            if (inst->m_pCollideRecord->meshCollide(i)->Stype != eST_Undefined) {
                if (method != CR_Box) mg++;
                continue;
            }
        }
        tIntersectInfo ii[64];
#ifdef HOST
        // online determinism (docs/online/ROLLBACK.md section 7): the triangle tests leave the spline / face / segment /
        // T / u / v fields unset, and intInfo[idx] = ii[j] passes them on (to the riders' contact cache,
        // cRider::CollideIntersectInfo): host stack words otherwise
        __builtin_memset(ii, 0, sizeof ii);
#endif /* HOST */
        t4MatrixVU imat(*meshMat);
        imat.transposeInverse();
        int inum = 0;
        bxSphereTree* tmpTree = 0;
        w.Transform(imat, 1.0f / inst->m_fScale);
        if (method == CR_Box) {
            inum = w.IsBoxInt(as3Vector(pMeshList->m_Mesh->m_fvMin), as3Vector(pMeshList->m_Mesh->m_fvMax), ii, 64);
        } else {
            if (w.IsInBoxTransformed(as3Vector(pMeshList->m_Mesh->m_fvMin), as3Vector(pMeshList->m_Mesh->m_fvMax))) {
                if (method == CR_SphereTree) {
                    tmpTree = cWorld_m_pTheWorld->getSphereTreeInfo(inst)->getMeshTree(mg);
                    inum = w.IsSphTreeInt(tmpTree, ii, 64);
                } else {
                    tPolyModelMesh* meshGeom = cWorld_m_pTheWorld->getPolyModelInfo(inst)->getMeshPolyModel(mg);
                    inum = w.IsMeshInt(meshGeom, pMeshList->m_Mesh->m_iFlags & 1, ii, 64);
                }
            }
            mg++;
        }
        w.UnTransform();
        for (int j = 0; j < inum; j++) {
#ifdef HOST
            if (idx >= num) {       // the hit-array guard: retail writes past the caller's array (worldinttypes.h)
                HostHitArrayFull("intersect_instanceIntersect", num);
                return idx;
            }
#endif /* HOST */
            ii[j].Inorm = *meshMat * ii[j].Inorm;
            intInfo[idx] = ii[j];
            intInfo[idx].Ipos = *meshMat * intInfo[idx].Ipos.scale(scaleVector);
            intInfo[idx].HitType = kHit_Mesh;
            intInfo[idx].Inst = inst;
            intInfo[idx].Mesh = i;
            intInfo[idx].Stype = -1;
            intInfo[idx].SphTree = tmpTree;
            intInfo[idx].Ivel = t4vect_Zero;
            intInfo[idx].Iangvel = t4vect_Zero;
            intInfo[idx].Patch = 0;
            if (inst->m_pCollideRecord->meshCollide(i)->Stype != eST_Undefined)
                intInfo[idx].Stype = inst->m_pCollideRecord->meshCollide(i)->Stype;
            idx++;
        }
    }
    return idx;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", staticSplineSegmentIntersect__9intersectP20tSplineSegmentRecordRC9tBoundBoxRC8t4VectorRbRfP14tIntersectInfo);
#ifdef SKIP_ASM
// The point of a spline's segment at w, and its slope there. The matrix has the cubic's coefficients in its rows.
static inline t4Vector splineEval(const tf4Matrix& emat, float w)
{
    t4Vector vw;
    vw.W() = 1.0f;
    vw.Z() = w;
    vw.Y() = w * vw.Z();
    vw.X() = w * vw.Y();
    return as4Matrix(emat) * vw;
}

static inline t4Vector splineSlope(const tf4Matrix& emat, float w)
{
    t4Vector vw;
    vw.W() = 0.0f;
    vw.Z() = 1.0f;
    vw.Y() = w * 2.0f;
    vw.X() = w * (w * 3.0f);
    return as4Matrix(emat) * vw;
}

void intersect::staticSplineSegmentIntersect(tSplineSegmentRecord* pSplineSeg, const tBoundBox& box,
                                             const t4Vector& intersectpos, bool& hit, float& intersectdist,
                                             tIntersectInfo* intersectinfo)
{
    if (box.MaxPoint.x < pSplineSeg->m_fvMin.m[0] || box.MinPoint.x > pSplineSeg->m_fvMax.m[0]
        || box.MaxPoint.y < pSplineSeg->m_fvMin.m[1] || box.MinPoint.y > pSplineSeg->m_fvMax.m[1]
        || box.MaxPoint.z < pSplineSeg->m_fvMin.m[2] || box.MinPoint.z > pSplineSeg->m_fvMax.m[2]) {
        return;
    }

    const float kTopSplit = 0.618034f;
    const float kBottomSplit = 1.0f - kTopSplit;
    int i;
    t4Vector lastp;
    float f0, f1, f2, f3;

    // Which of four chords of the curve is nearest?
    float x0 = 0.0f;
    float x3 = 1.0f;
    t4Vector nextp;
    t4Vector tmp;
    lastp = splineEval(pSplineSeg->m_fmBasisMat, x0);
    float cd = Vec4Length(intersectpos - lastp);
    int ci = 0;
    for (i = 1; i < 5; i++) {
        nextp = splineEval(pSplineSeg->m_fmBasisMat, i * 0.25f);
        tmp = nextp - lastp;
        float r = Vec4Dot(intersectpos - lastp, tmp) / Vec4Dot(tmp, tmp);
        r = bracket(0.0f, r, 1.0f);
        tmp = lastp + tmp * r;
        float d = Vec4Length(intersectpos - tmp);
        if (d < cd) {
            ci = i;
            cd = d;
        }
        lastp = nextp;
    }

    // A golden section search in the stretch of the curve around it.
    const float minx[5] = {0.0f, 0.0f, 0.0f, 0.25f, 0.25f};
    const float maxx[5] = {0.75f, 0.75f, 1.0f, 1.0f, 1.0f};
    x0 = minx[ci];
    x3 = maxx[ci];
    float x1 = x0 + (x3 - x0) * kBottomSplit;
    float x2 = x0 + (x3 - x0) * kTopSplit;
    lastp = splineEval(pSplineSeg->m_fmBasisMat, x0);
    f0 = Vec4Length(lastp - intersectpos);
    lastp = splineEval(pSplineSeg->m_fmBasisMat, x1);
    f1 = Vec4Length(lastp - intersectpos);
    lastp = splineEval(pSplineSeg->m_fmBasisMat, x2);
    f2 = Vec4Length(lastp - intersectpos);
    lastp = splineEval(pSplineSeg->m_fmBasisMat, x3);
    f3 = Vec4Length(lastp - intersectpos);
    float lastd = f2;
    float lastt = x2;
    for (i = 0; i < 24 && !(AbsF(x3 - x0) <= 0.0005f); i++) {
        if (f2 < f1) {
            x0 = x1;
            x1 = x2;
            x2 = x1 * kTopSplit + x3 * kBottomSplit;
            lastp = splineEval(pSplineSeg->m_fmBasisMat, x2);
            float tmp = Vec4Length(lastp - intersectpos);
            f0 = f1;
            f1 = f2;
            f2 = tmp;
            lastt = x2;
            lastd = tmp;
        } else {
            x3 = x2;
            x2 = x1;
            x1 = x2 * kTopSplit + x0 * kBottomSplit;
            lastp = splineEval(pSplineSeg->m_fmBasisMat, x1);
            float tmp = Vec4Length(lastp - intersectpos);
            f3 = f2;
            f2 = f1;
            f1 = tmp;
            lastt = x1;
            lastd = tmp;
        }
    }

    if (!hit || lastd < intersectdist) {
        hit = true;
        intersectdist = lastd;
        intersectinfo->Init();
        intersectinfo->Ipos = lastp;
        intersectinfo->Inorm = Vec4Normalize(splineSlope(pSplineSeg->m_fmBasisMat, lastt));
        intersectinfo->Stype = pSplineSeg->m_Parent->m_eSurfaceType;
        intersectinfo->Inst = 0;
        intersectinfo->Mesh = -1;
        intersectinfo->Spline = pSplineSeg->m_Parent;
        intersectinfo->T = lastt;
        intersectinfo->Seg = -1;
        intersectinfo->Patch = 0;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", intersectpatch__C15TerrainCallbackP12tPatchRecord);
#ifdef SKIP_ASM
void TerrainCallback::intersectpatch(tPatchRecord* patch) const
{
    if ((patch->m_sSurfaceFlags & tPatchRecord::kCollideFlags) != tPatchRecord::kCollideFlags) return;
    if (!intersecttype.IsInBox(as3Vector(patch->m_fvMin), as3Vector(patch->m_fvMax))) return;
    float param;
    t4Vector tmpPos;
    t4Vector tmpNorm;
    t2Vector uv;
    tAIFwdDiff* pFwdDiff;
    fwddiffcache->GetFwdDiff(*patch, &pFwdDiff);
    if (!intersecttype.IsPatchInt(patch, pFwdDiff, tmpPos, tmpNorm, param, uv, hint)) return;
#ifdef HOST
    if (numintersectinfo >= maxintersectinfo) {     // the hit-array guard (worldinttypes.h)
        HostHitArrayFull("TerrainCallback_intersectpatch", maxintersectinfo);
        return;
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
#endif

//100%
INCLUDE_ASM("intersect/intersect", intersectinstance__C15TerrainCallbackP15tInstanceRecord);
#ifdef SKIP_ASM
void TerrainCallback::intersectinstance(tInstanceRecord* inst) const
{
    if (!inst->m_pCollideRecord) return;
    if (inst->m_iFlags & tInstanceRecord::kBoxInRecord) {
        if (intersecttype.IsInBox(as3Vector(inst->m_fvMin), as3Vector(inst->m_fvMax))) {
            numintersectinfo += intersect::instanceIntersect(intersecttype, inst, &intersectinfo[numintersectinfo],
                                                             maxintersectinfo - numintersectinfo, kIntersect_Ridable);
        }
    } else if (inst->m_iFlags & tInstanceRecord::kBoxFromNode) {
        if (inst->m_pActiveNode && inst->m_pActiveNode->hasBoundBox()) {
            const tBoundBox* bb = inst->m_pActiveNode->getBoundBox();
            if (intersecttype.IsInBox(bb->MinPoint, bb->MaxPoint)) {
                numintersectinfo += intersect::instanceIntersect(intersecttype, inst, &intersectinfo[numintersectinfo],
                                                                 maxintersectinfo - numintersectinfo,
                                                                 kIntersect_Ridable);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", terrainIntersect__7cBXNashR19cWorldIntersectTypeP14tIntersectInfoiP8tIntHint);
#ifdef SKIP_ASM
int cBXNash::terrainIntersect(cWorldIntersectType& inttype, tIntersectInfo* intInfo, int maxInt, tIntHint* hint)
{
    int count;
    intersect(TerrainCallback(inttype, intInfo, maxInt, count, hint, TheAIFwdDiffCache),
              tBoundBox(inttype.getBoxMin(), inttype.getBoxMax()));
    return count;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", terrainIntersect__7cBXNashR19cWorldIntersectTypeR14tIntersectInfoP8tIntHint);
#ifdef SKIP_ASM
float cBXNash::terrainIntersect(cWorldIntersectType& w, tIntersectInfo& ti, tIntHint* hint)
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
INCLUDE_ASM("intersect/intersect", getGroundHeight__7cBXNashRC8t4VectorR8t4VectorT2);
#ifdef SKIP_ASM
bool cBXNash::getGroundHeight(const t4Vector& pos, t4Vector& ipos, t4Vector& inorm)
{
    float minZ = pos.z - 100000.0f;
    float maxZ = pos.z + 100000.0f;
    float idealParam = bracket(0.0f, (pos.z + 20.0f - minZ) / (maxZ - minZ), 1.0f);
    cWorldLine line(t4Vector(pos.x, pos.y, minZ, 1.0f), t4Vector(pos.x, pos.y, maxZ, 1.0f), idealParam,
                    kIntPrecision_High);
    int count;
    tIntersectInfo ii[64];
    intersect(TerrainCallback(line, ii, 64, count, 0, TheAIFwdDiffCache), VerticalLineProximityTest(pos));
    if (count == 0) return false;
    int bestI = 0;
    float bestParam = AbsF(ii[0].Ipos.z - pos.z);
    for (int i = 1; i < count; i++) {
        float dParam = AbsF((ii + i)->Ipos.z - pos.z);
        if (dParam < bestParam) {
            bestI = i;
            bestParam = dParam;
        } else if (dParam == bestParam && orderIntersectInfo(ii[i], ii[bestI])) {
            bestI = i;
        }
    }
    ipos = ii[bestI].Ipos;
    inorm = ii[bestI].Inorm;
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", intersectinstance__C20StaticObjectCallbackP15tInstanceRecord);
#ifdef SKIP_ASM
void StaticObjectCallback::intersectinstance(tInstanceRecord* inst) const
{
    int flags = includeridable ? kIntersect_All : kIntersect_Solid;
    if (inst->m_iFlags & tInstanceRecord::kBoxInRecord) {
        if (intersecttype.IsInBox(as3Vector(inst->m_fvMin), as3Vector(inst->m_fvMax))) {
            numintersectinfo += intersect::instanceIntersect(intersecttype, inst, &intersectinfo[numintersectinfo],
                                                             maxintersectinfo - numintersectinfo, flags);
        }
    } else if (inst->m_iFlags & tInstanceRecord::kBoxFromNode) {
        if (inst->m_pActiveNode->hasBoundBox()) {
            const tBoundBox* bb = inst->m_pActiveNode->getBoundBox();
            if (intersecttype.IsInBox(bb->MinPoint, bb->MaxPoint)) {
                numintersectinfo += intersect::instanceIntersect(intersecttype, inst, &intersectinfo[numintersectinfo],
                                                                 maxintersectinfo - numintersectinfo, flags);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", staticObjectIntersect__7cBXNashR19cWorldIntersectTypeP14tIntersectInfoib);
#ifdef SKIP_ASM
int cBXNash::staticObjectIntersect(cWorldIntersectType& inttype, tIntersectInfo* intInfo, int maxInt,
                                   bool includeRidable)
{
    int count;
    intersect(StaticObjectCallback(inttype, intInfo, maxInt, count, includeRidable),
              tBoundBox(inttype.getBoxMin(), inttype.getBoxMax()));
    return count;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", staticObjectIntersect__7cBXNashR19cWorldIntersectTypeR14tIntersectInfob);
#ifdef SKIP_ASM
float cBXNash::staticObjectIntersect(cWorldIntersectType& w, tIntersectInfo& ti, bool includeRidable)
{
    tIntersectInfo ii[128];
    int num = staticObjectIntersect(w, ii, 128, includeRidable);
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
INCLUDE_ASM("intersect/intersect", splineIntersect__7cBXNashRC8t4VectorP14tIntersectInfoUif);
#ifdef SKIP_ASM
bool cBXNash::splineIntersect(const t4Vector& bpos, tIntersectInfo* intInfo, unsigned int splineFilterMask,
                              float testRadius)
{
    bool hit;
    float intersectdist;
    tBoundBox box(bpos, bpos);
    box.expand(testRadius);
    intersect(SplineCallback(bpos, intInfo, splineFilterMask, hit, intersectdist, box), box);
    return hit;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", func_003388E0);
#ifdef SKIP_ASM
// Nothing calls it.
extern "C" void* func_003388E0(void* self, ...)
{
    return self;
}
#endif

// The queries of cOverlapList and cBXNash for the cells their shape crosses (intersect/nash.h).
#ifdef SKIP_ASM
template struct nash::privy::QueryHelper<OverlapInstancesCallback, OverlapInstancesCallback, tBoundBox>;
template struct nash::privy::QueryHelper<OverlapTypedCallback, OverlapTypedCallback, tBoundBox>;
template struct nash::privy::QueryHelper<OverlapPatchesAndInstancesCallback, OverlapPatchesAndInstancesCallback,
                                         tBoundBox>;
template struct nash::privy::QueryHelper<OverlapEverythingCallback, OverlapEverythingCallback, tBoundBox>;
#endif
HEADER_INCLUDE_ASM("intersect/intersect", helpX__Q34nash5privyt11QueryHelper3Z24OverlapInstancesCallbackZ24OverlapInstancesCallbackZ9tBoundBoxRC24OverlapInstancesCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);
HEADER_INCLUDE_ASM("intersect/intersect", helpX__Q34nash5privyt11QueryHelper3Z20OverlapTypedCallbackZ20OverlapTypedCallbackZ9tBoundBoxRC20OverlapTypedCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);
HEADER_INCLUDE_ASM("intersect/intersect", helpX__Q34nash5privyt11QueryHelper3Z34OverlapPatchesAndInstancesCallbackZ34OverlapPatchesAndInstancesCallbackZ9tBoundBoxRC34OverlapPatchesAndInstancesCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);
HEADER_INCLUDE_ASM("intersect/intersect", helpX__Q34nash5privyt11QueryHelper3Z25OverlapEverythingCallbackZ25OverlapEverythingCallbackZ9tBoundBoxRC25OverlapEverythingCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);
HEADER_INCLUDE_ASM("intersect/intersect", helpX__Q34nash5privyt11QueryHelper3Z15TerrainCallbackZ15TerrainCallbackZ9tBoundBoxRC15TerrainCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);
HEADER_INCLUDE_ASM("intersect/intersect", help__Q34nash5privyt11QueryHelper3Z15TerrainCallbackZ15TerrainCallbackZ25VerticalLineProximityTestRC15TerrainCallbackT1RC25VerticalLineProximityTestPCQ24nash4CellRCQ24nash7CellKey);
HEADER_INCLUDE_ASM("intersect/intersect", helpX__Q34nash5privyt11QueryHelper3Z20StaticObjectCallbackZ20StaticObjectCallbackZ9tBoundBoxRC20StaticObjectCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);
HEADER_INCLUDE_ASM("intersect/intersect", helpX__Q34nash5privyt11QueryHelper3Z14SplineCallbackZ14SplineCallbackZ9tBoundBoxRC14SplineCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);
