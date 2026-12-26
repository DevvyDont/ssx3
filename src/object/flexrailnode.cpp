#include "common.h"
#include "object/flexrailnode.h"

#include "ai/surfacetype.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "eefpu.h"
#include "intersect/bxnash.h"
#include "intersect/intersectinfo.h"
#include "minmax.h"
#include "object/floatrailnode.h"
#include "object/railspacenode.h"
#include "object/springrailnode.h"
#include "render/ps2graphicsman.h"
#include "render/simpletube.h"
#include "replay/bxreplayframe.h"
#include "util/objectinterface.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldrecords.h"

//100%
INCLUDE_ASM("object/flexrailnode", __13cFlexRailNode12tObjNodeTypeP15tInstanceRecordPC17tMakeFlexRailData);
#ifdef SKIP_ASM
// A matrix array whose elements have a constructor to run, though it does nothing (as EA's t4Matrix has).
struct tSegmentMatrix : t4Matrix {
    tSegmentMatrix() {}
};

cFlexRailNode::cFlexRailNode(tObjNodeType type, tInstanceRecord* pInst, const tMakeFlexRailData* data)
    : cInstanceNode(1, type, pInst)
{
    RailFlags = data->Flags;
    NumNodes = 0;
    for (int i = 0; i < 8; i++) {
        if ((&data->InstId1)[i] != tResourceID::Invalid()) NumNodes++;
    }
    Mats = new ("FlexNodeMats", 0x20000000, 0) tSegmentMatrix[NumNodes - 1];
    Tube = new ("Tube", 0x20000000, 0) cSimpleTube(NumNodes * 8 - 9);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", __13cFlexRailNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
cFlexRailNode::cFlexRailNode(const int bucket, cBxReplayFrame* data) : cInstanceNode(bucket, data)
{
    data->read((char*)static_cast<cFlexRailNodeState*>(this), sizeof(cFlexRailNodeState));
    Mats = new ("FlexNodeMats", 0x20000000, 0) tSegmentMatrix[NumNodes - 1];
    Tube = new ("Tube", 0x20000000, 0) cSimpleTube(NumNodes * 8 - 9);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", _$_13cFlexRailNode);
#ifdef SKIP_ASM
cFlexRailNode::~cFlexRailNode()
{
    if (Mats) cMemMan_free(Mats);
    delete Tube;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", update__13cFlexRailNode);
#ifdef SKIP_ASM
void cFlexRailNode::update()
{
    updateNodes();
    updateMats();
    updateSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateSpaceHash__13cFlexRailNode);
#ifdef SKIP_ASM
void cFlexRailNode::updateSpaceHash()
{
    tBoundBox oldBox = BoundBox;
    updateBoundBox();
    cObjectInterface_getNash()->movenode(nash::typed, Node, BoundBox, oldBox);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", render__13cFlexRailNode);
#ifdef SKIP_ASM
// Draws nothing: the loops that would are empty. The rail is seen as the meshes it hangs on.
void cFlexRailNode::render()
{
    cPS2GraphicsMan* grMan = cGraphicsMan_TheGraphicsMan;
    if (grMan->ClipBoundBox(BoundBox.MinPoint, BoundBox.MaxPoint, grMan->GetNetMatrix()) == GM_CLIPCODE_OUTSIDE) return;
    // (3 / 7) three times over where 4 / 7, 5 / 7 and 6 / 7 were meant.
    static t4Vector t[8] = {
        t4Vector(0.0f, 0.0f, 0.0f, 1.0f),
        t4Vector(0.0029154522f, 0.020408165f, 1.0f / 7.0f, 1.0f),
        t4Vector(0.023323618f, 0.08163266f, 0.2857143f, 1.0f),
        t4Vector(0.078717224f, 0.1836735f, 0.42857146f, 1.0f),
        t4Vector(0.078717224f, 0.1836735f, 0.42857146f, 1.0f),
        t4Vector(0.078717224f, 0.1836735f, 0.42857146f, 1.0f),
        t4Vector(0.078717224f, 0.1836735f, 0.42857146f, 1.0f),
        t4Vector(0.078717224f, 0.1836735f, 0.42857146f, 1.0f)};
    grMan->SetTexture(-1, 0);
    grMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    int numSegments = NumNodes - 1;
    for (int i = 0; i < numSegments; i++) {
        for (int j = 0; j < 8; j++) {
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", splineIntersect__13cFlexRailNodeRC8t4VectorN21UiRbRfP14tIntersectInfo);
#ifdef SKIP_ASM
// The point of a segment's curve at w, and its slope there. The matrix has the cubic's coefficients in its rows.
static inline t4Vector splineEval(const t4Matrix& emat, float w)
{
    t4Vector vw;
    vw.W() = 1.0f;
    vw.Z() = w;
    vw.Y() = w * vw.Z();
    vw.X() = w * vw.Y();
    return emat * vw;
}

static inline t4Vector splineSlope(const t4Matrix& emat, float w)
{
    t4Vector vw;
    vw.W() = 0.0f;
    vw.Z() = 1.0f;
    vw.Y() = w * 2.0f;
    vw.X() = w * (w * 3.0f);
    return emat * vw;
}

// The same search as intersect::staticSplineSegmentIntersect, over the segments.
void cFlexRailNode::splineIntersect(const t4Vector& minBpos, const t4Vector& maxBpos, const t4Vector& bpos,
                                    unsigned int splineFilterMask, bool& hit, float& dist, tIntersectInfo* intInfo)
{
    if ((RailFlags & splineFilterMask) == 0) return;
    for (int seg = 0; seg < NumNodes - 1; seg++) {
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
        const t4Matrix& mat = Mats[seg];
        lastp = splineEval(mat, x0);
        float cd = Vec4Length(bpos - lastp);
        int ci = 0;
        for (i = 1; i < 5; i++) {
            nextp = splineEval(mat, i * 0.25f);
            tmp = nextp - lastp;
            float r = Vec4Dot(bpos - lastp, tmp) / Vec4Dot(tmp, tmp);
            r = bracket(0.0f, r, 1.0f);
            tmp = lastp + tmp * r;
            float d = Vec4Length(bpos - tmp);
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
        lastp = splineEval(mat, x0);
        f0 = Vec4Length(lastp - bpos);
        lastp = splineEval(mat, x1);
        f1 = Vec4Length(lastp - bpos);
        lastp = splineEval(mat, x2);
        f2 = Vec4Length(lastp - bpos);
        lastp = splineEval(mat, x3);
        f3 = Vec4Length(lastp - bpos);
        float lastd = f2;
        float lastt = x2;
        for (i = 0; i < 24 && !(AbsF(x3 - x0) <= 0.0005f); i++) {
            if (f2 < f1) {
                x0 = x1;
                x1 = x2;
                x2 = x1 * kTopSplit + x3 * kBottomSplit;
                lastp = splineEval(mat, x2);
                float tmp = Vec4Length(lastp - bpos);
                f0 = f1;
                f1 = f2;
                f2 = tmp;
                lastt = x2;
                lastd = tmp;
            } else {
                x3 = x2;
                x2 = x1;
                x1 = x2 * kTopSplit + x0 * kBottomSplit;
                lastp = splineEval(mat, x1);
                float tmp = Vec4Length(lastp - bpos);
                f3 = f2;
                f2 = f1;
                f1 = tmp;
                lastt = x1;
                lastd = tmp;
            }
        }

        if (!hit || lastd < dist) {
            hit = true;
            dist = lastd;
            intInfo->Init();
            intInfo->Ipos = lastp;
            intInfo->Inorm = Vec4Normalize(splineSlope(mat, lastt));
            intInfo->Inst = Instance;
            intInfo->Mesh = getMesh(seg);
            intInfo->Seg = seg;
            intInfo->Spline = 0;
            intInfo->T = lastt;
            int mesh = intInfo->Mesh;
            if (mesh <= 0) mesh = 0;
            if (Instance->m_pCollideRecord->meshCollide(mesh)->Stype == eST_Undefined) {
                intInfo->Stype = eST_Default;
            } else {
                intInfo->Stype = Instance->m_pCollideRecord->meshCollide(mesh)->Stype;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", writeToReplayFrame__13cFlexRailNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
void cFlexRailNode::writeToReplayFrame(cBxReplayFrame* data)
{
    cInstanceNode::writeToReplayFrame(data);
    data->write((const char*)static_cast<cFlexRailNodeState*>(this), sizeof(cFlexRailNodeState));
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", addSpaceHash__13cFlexRailNode);
#ifdef SKIP_ASM
void cFlexRailNode::addSpaceHash()
{
    Node = new ("FlexRailSpaceNode", 0x20000000, 0) cFlexRailSpaceNode;
    Node->FlexNode = this;
    cObjectInterface_getNash()->addnode(nash::typed, Node, BoundBox);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", remSpaceHash__13cFlexRailNode);
#ifdef SKIP_ASM
void cFlexRailNode::remSpaceHash()
{
    cObjectInterface_getNash()->remnode(nash::typed, Node, BoundBox);
    delete Node;
    Node = 0;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", __14cFloatRailNodeP15tInstanceRecordPC18tMakeFloatRailData);
#ifdef SKIP_ASM
cFloatRailNode::cFloatRailNode(tInstanceRecord* pInst, const tMakeFloatRailData* data)
    : cFlexRailNode(ATYPE_FLOATRAIL, pInst, (const tMakeFlexRailData*)data)
{
    LSpring = data->LSpring;
    LDamp = data->LDamp;
    ForceScale = data->ForceScale;
    tResourceID instIds[8];
    int meshes[8];
    int numNodes = 0;
    const tResourceID* pInstId = &data->InstId1;
    const int* pMesh = &data->Mesh1;
    for (int i = 0; i < 8; i++, pInstId++, pMesh++) {
        if (*pInstId != tResourceID::Invalid()) {
            instIds[numNodes] = *pInstId;
            meshes[numNodes] = *pMesh;
            numNodes++;
        }
    }
    Nodes = new ("FloatRailNodes", 0x20000000, 0) tFloatRailNode[NumNodes];
    for (int i = 0; i < NumNodes; i++) {
        Nodes[i].InstId = instIds[i];
        Nodes[i].Mesh = meshes[i];
        Nodes[i].Vel = t4vect_Zero;
        Nodes[i].Force = t4vect_Zero;
        getPosition(Nodes[i]);
        Nodes[i].OPos = Nodes[i].Pos;
    }
    cFloatRailNode::updateMats();
    cFloatRailNode::updateBoundBox();
    addSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", __14cFloatRailNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
cFloatRailNode::cFloatRailNode(const int bucket, cBxReplayFrame* data) : cFlexRailNode(bucket, data)
{
    data->read((char*)static_cast<cFloatRailNodeState*>(this), sizeof(cFloatRailNodeState));
    Nodes = new ("FloatRailNodes", 0x20000000, 0) tFloatRailNode[NumNodes];
    data->read((char*)Nodes, NumNodes * sizeof(tFloatRailNode));
    cFloatRailNode::updateMats();
    cFloatRailNode::updateBoundBox();
    addSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", _$_14cFloatRailNode);
#ifdef SKIP_ASM
cFloatRailNode::~cFloatRailNode()
{
    remSpaceHash();
    if (Nodes) cMemMan_free(Nodes);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateBoundBox__14cFloatRailNode);
#ifdef SKIP_ASM
void cFloatRailNode::updateBoundBox()
{
    BoundBox.MinPoint = BoundBox.MaxPoint = Nodes[0].Pos;
    for (int i = 1; i < NumNodes; i++) BoundBox.add(Nodes[i].Pos);
    BoundBox.expand(200.0f);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", getPosition__C14cFloatRailNodeR14tFloatRailNode);
#ifdef SKIP_ASM
void cFloatRailNode::getPosition(tFloatRailNode& node) const
{
    t4Matrix mat;
    cInstanceNode::buildMeshMat(cObjectInterface_getWorld()->getInstanceResource(node.InstId), node.Mesh, &mat);
    t4Vector pos = mat.getOffset();
    node.OPos = pos;
    node.Pos = pos;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateMats__14cFloatRailNode);
#ifdef SKIP_ASM
void cFloatRailNode::updateMats()
{
    int i = 0;
    updateMat(Mats[i++], Nodes[0].Pos, Nodes[0].Pos, Nodes[1].Pos, Nodes[2].Pos);
    for (; i < NumNodes - 2; i++) {
        updateMat(Mats[i], Nodes[i - 1].Pos, Nodes[i].Pos, Nodes[i + 1].Pos, Nodes[i + 2].Pos);
    }
    updateMat(Mats[i], Nodes[i - 1].Pos, Nodes[i].Pos, Nodes[i + 1].Pos, Nodes[i + 1].Pos);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", applyForce__14cFloatRailNodeRC14tIntersectInfoRC8t4Vector);
#ifdef SKIP_ASM
void cFloatRailNode::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    if (intInfo.Seg >= 0) {
        Nodes[intInfo.Seg].Force += force * (1.0f - intInfo.T);
        Nodes[intInfo.Seg + 1].Force += force * intInfo.T;
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateIntersectInfo__14cFloatRailNodeR14tIntersectInfo);
#ifdef SKIP_ASM
// Weighs the two nodes the wrong way round (applyForce has it right).
void cFloatRailNode::updateIntersectInfo(tIntersectInfo& intInfo)
{
    if (intInfo.Seg >= 0) {
        intInfo.Ivel += Nodes[intInfo.Seg].Vel * intInfo.T;
        intInfo.Ivel += Nodes[intInfo.Seg + 1].Vel * (1.0f - intInfo.T);
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateNodes__14cFloatRailNode);
#ifdef SKIP_ASM
// A node whose own instance moves goes with it.
void cFloatRailNode::updateNodes()
{
    float dt = cObjectInterface_getUpdateTime();
    tFloatRailNode* node = Nodes;
    for (int i = 0; i < NumNodes; i++, node++) {
        if (cObjectInterface_getWorld()->getInstanceResource(node->InstId)->m_pActiveNode) getPosition(*node);
        t4Vector accel = -LSpring * (node->Pos - node->OPos) + ForceScale * node->Force;
        accel += -LDamp * node->Vel;
        node->Pos += dt * node->Vel;
        node->Vel += dt * accel;
        node->Force = t4vect_Zero;
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", writeToReplayFrame__14cFloatRailNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
void cFloatRailNode::writeToReplayFrame(cBxReplayFrame* data)
{
    cFlexRailNode::writeToReplayFrame(data);
    data->write((const char*)static_cast<cFloatRailNodeState*>(this), sizeof(cFloatRailNodeState));
    data->write((const char*)Nodes, NumNodes * sizeof(tFloatRailNode));
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", __15cSpringRailNodeP15tInstanceRecordPC19tMakeSpringRailData);
#ifdef SKIP_ASM
cSpringRailNode::cSpringRailNode(tInstanceRecord* pInst, const tMakeSpringRailData* data)
    : cFlexRailNode(ATYPE_SPRINGRAIL, pInst, (const tMakeFlexRailData*)data)
{
    ASpring = data->ASpring;
    ADamp = data->ADamp;
    TorqueScale = data->TorqueScale;
    tResourceID instIds[8];
    int meshes[8];
    int numNodes = 0;
    const tResourceID* pInstId = &data->InstId1;
    const int* pMesh = &data->Mesh1;
    for (int i = 0; i < 8; i++, pInstId++, pMesh++) {
        if (*pInstId != tResourceID::Invalid()) {
            instIds[numNodes] = *pInstId;
            meshes[numNodes] = *pMesh;
            numNodes++;
        }
    }
    Nodes = new ("SpringRailNodes", 0x20000000, 0) tSpringRailNode[NumNodes];
    for (int i = 0; i < NumNodes; i++) {
        Nodes[i].InstId = instIds[i];
        Nodes[i].Mesh = meshes[i];
        Nodes[i].W = t4vect_Zero;
        Nodes[i].T = t4vect_Zero;
        Nodes[i].O = t4vect_Zero;
        Nodes[i].V = t4vect_Zero;
        getPosition(Nodes[i]);
    }
    for (int i = 0; i < NumNodes - 1; i++) Nodes[i].V = Nodes[i + 1].P - Nodes[i].P;
    cSpringRailNode::updateMats();
    cSpringRailNode::updateBoundBox();
    addSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", __15cSpringRailNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
cSpringRailNode::cSpringRailNode(const int bucket, cBxReplayFrame* data) : cFlexRailNode(bucket, data)
{
    data->read((char*)static_cast<cSpringRailNodeState*>(this), sizeof(cSpringRailNodeState));
    Nodes = new ("SpringRailNodes", 0x20000000, 0) tSpringRailNode[NumNodes];
    data->read((char*)Nodes, NumNodes * sizeof(tSpringRailNode));
    cSpringRailNode::updateMats();
    addSpaceHash();
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", _$_15cSpringRailNode);
#ifdef SKIP_ASM
cSpringRailNode::~cSpringRailNode()
{
    remSpaceHash();
    if (Nodes) cMemMan_free(Nodes);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateBoundBox__15cSpringRailNode);
#ifdef SKIP_ASM
void cSpringRailNode::updateBoundBox()
{
    BoundBox.MinPoint = BoundBox.MaxPoint = Nodes[0].P;
    for (int i = 1; i < NumNodes; i++) BoundBox.add(Nodes[i].P);
    BoundBox.expand(200.0f);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", getPosition__C15cSpringRailNodeR15tSpringRailNode);
#ifdef SKIP_ASM
void cSpringRailNode::getPosition(tSpringRailNode& node) const
{
    t4Matrix mat;
    cInstanceNode::buildMeshMat(cObjectInterface_getWorld()->getInstanceResource(node.InstId), node.Mesh, &mat);
    t4Vector pos = mat.getOffset();
    node.P = pos;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateMats__15cSpringRailNode);
#ifdef SKIP_ASM
void cSpringRailNode::updateMats()
{
    int i = 0;
    updateMat(Mats[i++], Nodes[0].P, Nodes[0].P, Nodes[1].P, Nodes[2].P);
    for (; i < NumNodes - 2; i++) {
        updateMat(Mats[i], Nodes[i - 1].P, Nodes[i].P, Nodes[i + 1].P, Nodes[i + 2].P);
    }
    updateMat(Mats[i], Nodes[i - 1].P, Nodes[i].P, Nodes[i + 1].P, Nodes[i + 1].P);
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", applyForce__15cSpringRailNodeRC14tIntersectInfoRC8t4Vector);
#ifdef SKIP_ASM
// Bends every piece up to the one that was hit, the longer ones more. The force counts up to a length of 200.
void cSpringRailNode::applyForce(const tIntersectInfo& intInfo, const t4Vector& force)
{
    float length = Vec4Length(force);
    t4Vector clampedForce;
    if (length > 200.0f) {
        clampedForce = force * (200.0f / length);
    } else {
        clampedForce = force;
    }
    if (intInfo.Seg < 0) return;
    t4Vector arm = intInfo.Ipos - Nodes[0].P;
    t4Vector torque = Vec3Cross(clampedForce, arm);
    float armLength = Vec4Length(arm);
    for (int i = 0; i < intInfo.Seg; i++) {
        t4Vector pieceArm = arm;
        pieceArm *= Vec4Length(Nodes[i].V) / Vec4Length(pieceArm);
        Nodes[i].T += torque * (Vec4Length(Nodes[i].V) / armLength) * TorqueScale;
    }
    Nodes[intInfo.Seg].T += torque * (Vec4Length(intInfo.Ipos - Nodes[intInfo.Seg].P) / armLength) * TorqueScale;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateIntersectInfo__15cSpringRailNodeR14tIntersectInfo);
#ifdef SKIP_ASM
void cSpringRailNode::updateIntersectInfo(tIntersectInfo& intInfo)
{
    if (intInfo.Seg < 0) return;
    for (int i = 0; i <= intInfo.Seg; i++) {
        intInfo.Ivel += Vec3Cross(intInfo.Ipos - Nodes[i].P, Nodes[i].W);
    }
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", updateNodes__15cSpringRailNode);
#ifdef SKIP_ASM
void cSpringRailNode::updateNodes()
{
    float dt = cObjectInterface_getUpdateTime();
    t4Vector torque[8];
    for (int i = 0; i < NumNodes - 1; i++) {
        torque[i] = -ASpring * Nodes[i].O;
        torque[i] += -ADamp * Nodes[i].W;
    }
    for (int i = 0; i < NumNodes - 1; i++) torque[i] += Nodes[i].T;
    for (int i = 0; i < NumNodes - 1; i++) {
        t4Vector accel;
        accel = dt * torque[i];
        Nodes[i].O += dt * Nodes[i].W;
        Nodes[i].W += accel;
    }
    // Each piece keeps its length and starts where the one before it ends, turned by all of them.
    t4Vector angle = t4vect_Zero;
    for (int i = 0; i < NumNodes - 1; i++) {
        angle += Nodes[i].O;
        float length = Vec4Length(Nodes[i].V);
        t4Vector piece = Vec4Normalize(Nodes[i].V + Vec3Cross(Nodes[i].V, angle)) * length;
        Nodes[i + 1].P = Nodes[i].P + piece;
    }
    for (int i = 0; i < NumNodes; i++) Nodes[i].T = t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("object/flexrailnode", writeToReplayFrame__15cSpringRailNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
void cSpringRailNode::writeToReplayFrame(cBxReplayFrame* data)
{
    cFlexRailNode::writeToReplayFrame(data);
    data->write((const char*)static_cast<cSpringRailNodeState*>(this), sizeof(cSpringRailNodeState));
    data->write((const char*)Nodes, NumNodes * sizeof(tSpringRailNode));
}
#endif
