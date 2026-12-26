#ifndef OBJECT_SPRINGRAILNODE_H
#define OBJECT_SPRINGRAILNODE_H
#pragma interface

// cSpringRailNode: a rail that bends like a rod held at its first node: each piece turns against a spring.
//
// The names are EA's, from SSX On Tour's debug data. Where the layout comes from: docs/classes/flexrailnode.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "object/flexrailnode.h"
#include "world/resourceid.h"
#include "wscript/wscriptnull.h"

struct tSpringRailNode {
    t4Vector P;                     // 0x00 where it is
    t4Vector V;                     // 0x10 to the next node, at rest
    t4Vector O;                     // 0x20 how far the piece after it is turned: an axis times an angle
    t4Vector W;                     // 0x30 how fast it turns
    t4Vector T;                     // 0x40 the torque from the riders, for one step
    tResourceID InstId;             // 0x50
    int Mesh;                       // 0x54
    char unk_058[0x8];
};

CHECK_OFFSET(tSpringRailNode, P, 0x00);
CHECK_OFFSET(tSpringRailNode, V, 0x10);
CHECK_OFFSET(tSpringRailNode, O, 0x20);
CHECK_OFFSET(tSpringRailNode, W, 0x30);
CHECK_OFFSET(tSpringRailNode, T, 0x40);
CHECK_OFFSET(tSpringRailNode, InstId, 0x50);
CHECK_OFFSET(tSpringRailNode, Mesh, 0x54);
CHECK_SIZE(tSpringRailNode, 0x60);

// The arguments of the world scripts' MakeSpringRail; the first ones are tMakeFlexRailData's.
struct tMakeSpringRailData {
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
    int Flags;                      // 0x44
    float ASpring;                  // 0x48
    float ADamp;                    // 0x4C
    float TorqueScale;              // 0x50
    WScriptNullType null;           // 0x54

    tMakeSpringRailData() {}
    tMakeSpringRailData(tResourceID _InstId, tResourceID _InstId1, tResourceID _InstId2, tResourceID _InstId3,
                        tResourceID _InstId4, tResourceID _InstId5, tResourceID _InstId6, tResourceID _InstId7,
                        tResourceID _InstId8, int _Mesh1, int _Mesh2, int _Mesh3, int _Mesh4, int _Mesh5,
                        int _Mesh6, int _Mesh7, int _Mesh8, int _Flags, float _ASpring, float _ADamp,
                        float _TorqueScale, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), InstId1(_InstId1), InstId2(_InstId2), InstId3(_InstId3), InstId4(_InstId4),
          InstId5(_InstId5), InstId6(_InstId6), InstId7(_InstId7), InstId8(_InstId8), Mesh1(_Mesh1),
          Mesh2(_Mesh2), Mesh3(_Mesh3), Mesh4(_Mesh4), Mesh5(_Mesh5), Mesh6(_Mesh6), Mesh7(_Mesh7),
          Mesh8(_Mesh8), Flags(_Flags), ASpring(_ASpring), ADamp(_ADamp), TorqueScale(_TorqueScale), null(_null)
    {
    }
};

CHECK_OFFSET(tMakeSpringRailData, InstId, 0x00);
CHECK_OFFSET(tMakeSpringRailData, InstId1, 0x04);
CHECK_OFFSET(tMakeSpringRailData, InstId8, 0x20);
CHECK_OFFSET(tMakeSpringRailData, Mesh1, 0x24);
CHECK_OFFSET(tMakeSpringRailData, Mesh8, 0x40);
CHECK_OFFSET(tMakeSpringRailData, Flags, 0x44);
CHECK_OFFSET(tMakeSpringRailData, ASpring, 0x48);
CHECK_OFFSET(tMakeSpringRailData, ADamp, 0x4C);
CHECK_OFFSET(tMakeSpringRailData, TorqueScale, 0x50);
CHECK_OFFSET(tMakeSpringRailData, null, 0x54);
CHECK_SIZE(tMakeSpringRailData, 0x58);

struct cSpringRailNodeState {
    float ASpring;                  // 0x0 the spring, angular
    float ADamp;                    // 0x4
    float TorqueScale;              // 0x8 how much of a rider's torque it takes
};

struct cSpringRailNode : public cFlexRailNode, public cSpringRailNodeState {
    tSpringRailNode* Nodes;

    cSpringRailNode(tInstanceRecord* pInst, const tMakeSpringRailData* data);
    cSpringRailNode(const int bucket, cBxReplayFrame* data);
    virtual ~cSpringRailNode();
    virtual void updateBoundBox();
    virtual void updateNodes();
    virtual void updateMats();
    virtual void applyForce(const tIntersectInfo& intInfo, const t4Vector& force);
    virtual void updateIntersectInfo(tIntersectInfo& intInfo);
    virtual int getMesh(int seg);
    void getPosition(tSpringRailNode& node) const;             // from its instance's mesh
    virtual void writeToReplayFrame(cBxReplayFrame* data);
};

CHECK_OFFSET(cSpringRailNode, Nodes, 0x070);
CHECK_SIZE(cSpringRailNode, 0x080);
RETAIL_VTABLE_ALIAS("_vt$15cSpringRailNode", "cSpringRailNode_vtbl")

#endif /* OBJECT_SPRINGRAILNODE_H */
