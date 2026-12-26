# nash, cBXNash and cOverlapList (include/intersect/): where the names and the layouts come from

The octree of the world, and the queries on it. The code is EA's own: SSX On Tour's debug build has it line by line, and
the July 2003 preview's symbols name the same functions.

**Tags.** *[O]* On Tour's debug data; *[P]* the preview's symbols and assert strings; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The octree (intersect/nash.h)

- **Names.** *[O]* the namespace `nash` with `Nash` 0xA4, `Octant` 0x14, `Cell` 0x2C, `NodeList` 0x4, `Node` 0x8, `CellKey`
  0x10, the enums `ProximityResult` and `NodeType`, and the functions.
  `kLeafLevel` is our name.
- **Template instances.** *[P]* `helpX__Q34nash5privyt11QueryHelper3Z...Z9tBoundBox`: the queries are members of
  `nash::privy::QueryHelper<ONCROSS, ONINSIDE, TEST>`, a class without data, with a specialisation for a box. Retail has
  one copy of each instance; the units that hold them ask for it with an explicit instantiation and a
  `HEADER_INCLUDE_ASM` line, in retail's order.
- **`Cell::descend`** is a member template: `descend__H1Z14SplineCallback_CQ24nash4CellRCX01_v`.
- **Sizes.** *[R]* `cMemMan_alloc(0x2C, "Cell", 0x20000000)`; `cGame::load` allocates `cBXNash` with 168 bytes ("Nash").

## The game's part (intersect/bxnash.h, intersect.h, nashcallbacks.h)

- `cBXNash` *[O]* 0xA8: a `nash::Nash` and the AI's cache of patches. `cTypedSpaceNode` *[O]* 0xC: a `nash::Node` with an
  `eSpaceNodeType`.
- The callbacks' names, members and constructors are On Tour's. *[P]* the asserts `numintersectinfo < maxintersectinfo` and
  `number < maximum` are of the same files. Retail has no check in their place, so a list that is full is written past
  its end; the host stops instead (`HostHitArrayFull`).

## cOverlapList (intersect/overlaplist.h)

*[O]* 0xA14, the same members and offsets. *[R]* allocated for each rider ("OverlapList") and eight times for the lights
("RTLOverlapList").

## The compiler's flag

EA's inline functions give retail's code only with `-fforce-addr` (every address goes into a register first). Without it the
units needed their own copies of the octree with the addresses taken by hand. The same flag is what the units that file
things in the octree need (configure.py lists them).
