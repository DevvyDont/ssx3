# The flexible rails (include/object/flexrailnode.h, floatrailnode.h, springrailnode.h): where the names and the layouts come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and constructors;
*[U]* how retail uses it.

Names, members and the functions' signatures are On Tour's. EA's file is d:/ssx/code/source/object/flexrailnode.cpp *[P]*.

| Class | Size | Node type | Vtable |
|---|---|---|---|
| `cFlexRailNode` | 0x60 | none of its own (`updateBoundBox` is pure) | `cFlexRailNode_vtbl` (0x004900D0), 50 slots |
| `cFloatRailNode` | 0x80 | `ATYPE_FLOATRAIL` | `cFloatRailNode_vtbl` |
| `cSpringRailNode` | 0x80 | `ATYPE_SPRINGRAIL` | `cSpringRailNode_vtbl` |

- The base is `cInstanceNode` (0x1C), not `cMoveNode`: a rail has no modifiers.
- The `State` base classes are On Tour's: what a replay frame holds of a rail, written and read as one block. The PC
  packs them more tightly than the PS2's compiler does; nothing goes by the offsets there.
- *[R]* the constructor counts the ids that are not -1 (of 8), allocates `NumNodes - 1` matrices ("FlexNodeMats") and a
  `cSimpleTube` of `NumNodes * 8 - 9` segments ("Tube"). `addSpaceHash` allocates the `cFlexRailSpaceNode` (0x10).
- `tMakeFlexRailData` (0x48) is the part the two kinds' script data begin with *[O]*.
- The file needs `-fforce-addr` for `splineIntersect`; it is set in configure.py, and no other function differs.

## What EA's code does that looks wrong

- `cFloatRailNode::updateIntersectInfo` gives the two ends of the segment each other's weights.
- `render` moves the tube's points and draws nothing with them.
