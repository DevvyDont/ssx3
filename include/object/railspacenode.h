#ifndef OBJECT_RAILSPACENODE_H
#define OBJECT_RAILSPACENODE_H

// What files a rail in the octree of the world (intersect/nash.h): an object's rail, by its modifier.

#include "intersect/bxnash.h"
#include "layout.h"

struct cFlexRailNode;
struct cRailModifier;

struct cRailSpaceNode : cTypedSpaceNode {
    cRailModifier* Rail;
};

// The same for a rail that bends.
struct cFlexRailSpaceNode : cTypedSpaceNode {
    cFlexRailNode* FlexNode;

    cFlexRailSpaceNode() { settype(kSNT_FlexRail); }
};

CHECK_OFFSET(cRailSpaceNode, Rail, 0x0C);
CHECK_SIZE(cRailSpaceNode, 0x10);
CHECK_OFFSET(cFlexRailSpaceNode, FlexNode, 0x0C);
CHECK_SIZE(cFlexRailSpaceNode, 0x10);

#endif /* OBJECT_RAILSPACENODE_H */
