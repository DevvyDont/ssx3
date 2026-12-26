#ifndef OBJECT_FLEXRAILNODE_H
#define OBJECT_FLEXRAILNODE_H
#pragma interface

// cFlexRailNode: a rail that moves under the riders. It hangs on up to eight instances (its nodes); between two of them
// it is a Catmull-Rom curve. cFloatRailNode and cSpringRailNode move the nodes, each in its own way.
//
// The names are EA's, from SSX On Tour's debug data. Where the layout comes from: docs/classes/flexrailnode.md.

#include "layout.h"
#include "vtable.h"
#include "bx/boundbox.h"
#include "bx/math3d.h"
#include "object/instancenode.h"
#include "world/resourceid.h"

struct cBxReplayFrame;
struct cFlexRailSpaceNode;
struct cSimpleTube;
struct tInstanceRecord;
struct tIntersectInfo;

// What the world scripts' MakeFloatRail and MakeSpringRail have in common.
struct tMakeFlexRailData {
    tResourceID InstId;             // 0x00 the rail; none: the script's own instance
    tResourceID InstId1;            // 0x04 what it hangs on, up to eight, in order
    tResourceID InstId2;            // 0x08
    tResourceID InstId3;            // 0x0C
    tResourceID InstId4;            // 0x10
    tResourceID InstId5;            // 0x14
    tResourceID InstId6;            // 0x18
    tResourceID InstId7;            // 0x1C
    tResourceID InstId8;            // 0x20
    int Mesh1;                      // 0x24 and which mesh of each
    int Mesh2;                      // 0x28
    int Mesh3;                      // 0x2C
    int Mesh4;                      // 0x30
    int Mesh5;                      // 0x34
    int Mesh6;                      // 0x38
    int Mesh7;                      // 0x3C
    int Mesh8;                      // 0x40
    int Flags;                      // 0x44 -> RailFlags
};

CHECK_OFFSET(tMakeFlexRailData, InstId1, 0x04);
CHECK_OFFSET(tMakeFlexRailData, Mesh1, 0x24);
CHECK_OFFSET(tMakeFlexRailData, Flags, 0x44);

// What a replay frame has of it.
struct cFlexRailNodeState {
    int NumNodes;                   // 0x00
    int RailFlags;                  // 0x04 what may grind it (splineIntersect's splineFilterMask)
    tBoundBox BoundBox;             // 0x10
};

CHECK_SIZE(cFlexRailNodeState, 0x30);

extern t4Matrix CatmullRom;

// Rows and columns change places.
// PORT: the PS2's 128-bit integer registers; elsewhere plain C.
static inline void Mat4Transpose(t4Matrix* m)
{
#if EE_INLINE_ASM
    typedef int tQuad __attribute__((mode(TI)));
    tQuad r0, r1, r2, r3, t0, t1, t2, t3;
    __asm__ __volatile__(
        "lq      %0, 0x0(%8)\n"
        "lq      %1, 0x10(%8)\n"
        "lq      %2, 0x20(%8)\n"
        "lq      %3, 0x30(%8)\n"
        "pextlw  %4, %1, %0\n"
        "pextuw  %5, %1, %0\n"
        "pextlw  %6, %3, %2\n"
        "pextuw  %7, %3, %2\n"
        "pcpyld  %0, %6, %4\n"
        "pcpyud  %1, %4, %6\n"
        "pcpyld  %2, %7, %5\n"
        "pcpyud  %3, %5, %7\n"
        "sq      %0, 0x0(%8)\n"
        "sq      %1, 0x10(%8)\n"
        "sq      %2, 0x20(%8)\n"
        "sq      %3, 0x30(%8)\n"
        : "=&r"(r0), "=&r"(r1), "=&r"(r2), "=&r"(r3), "=&r"(t0), "=&r"(t1), "=&r"(t2), "=&r"(t3)
        : "r"(m)
        : "memory");
#else
    t4Matrix in = *m;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) (&m->row[i].x)[j] = in.row[j][i];
    }
#endif
}

struct cFlexRailNode : public cInstanceNode, public cFlexRailNodeState {
    t4Matrix* Mats;                 // 0x050 [NumNodes - 1] the curve between two nodes, coefficients in rows
    cFlexRailSpaceNode* Node;       // 0x054 its place in the world's octree
    cSimpleTube* Tube;              // 0x058

    cFlexRailNode(tObjNodeType type, tInstanceRecord* pInst, const tMakeFlexRailData* data);
    cFlexRailNode(const int bucket, cBxReplayFrame* data);
    virtual ~cFlexRailNode();
    virtual void updateNodes();
    virtual void updateMats();
    virtual int getMesh(int seg);
    virtual void updateBoundBox() = 0;
    virtual void applyForce(const tIntersectInfo& intInfo, const t4Vector& force);
    virtual void updateIntersectInfo(tIntersectInfo& intInfo);
    virtual bool isFlexRail() const;
    virtual void update();
    virtual void render();
    virtual void writeToReplayFrame(cBxReplayFrame* data);
    // The curve from p1 to p2.
    void updateMat(t4Matrix& mat, const t4Vector& p0, const t4Vector& p1, const t4Vector& p2, const t4Vector& p3);
    void addSpaceHash();
    void remSpaceHash();
    void updateSpaceHash();
    // The nearest point of the rail to bpos, if it is nearer than dist or nothing was hit so far.
    void splineIntersect(const t4Vector& minBpos, const t4Vector& maxBpos, const t4Vector& bpos,
                         unsigned int splineFilterMask, bool& hit, float& dist, tIntersectInfo* intInfo);
};

#ifndef OBJECT_ALL_IN_ONE_OBJECT // which has retail's copy
inline void cFlexRailNode::updateMat(t4Matrix& mat, const t4Vector& p0, const t4Vector& p1, const t4Vector& p2,
                                     const t4Vector& p3)
{
    t4Vector x = CatmullRom * t4Vector(p0[0], p1[0], p2[0], p3[0]);
    t4Vector y = CatmullRom * t4Vector(p0[1], p1[1], p2[1], p3[1]);
    t4Vector z = CatmullRom * t4Vector(p0[2], p1[2], p2[2], p3[2]);
    mat.row[0] = x;
    mat.row[1] = y;
    mat.row[2] = z;
    mat.row[3] = t4Vector(0.0f, 0.0f, 0.0f, 1.0f);
    Mat4Transpose(&mat);
}
#endif

CHECK_OFFSET(cFlexRailNode, Mats, 0x050);
CHECK_OFFSET(cFlexRailNode, Node, 0x054);
CHECK_OFFSET(cFlexRailNode, Tube, 0x058);
CHECK_SIZE(cFlexRailNode, 0x60);
RETAIL_VTABLE_ALIAS("_vt$13cFlexRailNode", "cFlexRailNode_vtbl")

#endif /* OBJECT_FLEXRAILNODE_H */
