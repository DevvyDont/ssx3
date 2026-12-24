# FrustumIntersector (include/main/gamerender.h): where the names and the layout come from

A local object of cGame::render, 0x81D0 bytes, one a view. Retail's code: main/frustum.cpp (0x229FC8 to 0x22ADD8).

**Sources.** *[O]* SSX On Tour's debug data: class FrustumIntersector (0x8210, in main/all_in_one_main.cpp), its members and
the getters of the lists; from `world` on every retail offset is On Tour's less 0x40, because On Tour's two
PSPFrustumAABBIntersector members are 0x60 bytes and retail's are 0x40 matrices. *[P]* the July 2003 preview's asserts in
gamerender.cpp, "numinstancesinside < arraysize(instancesinside)" and so on. *[R]* the constructor. *[U]* how retail uses
the field. FrustumCallback is On Tour's too, with pointers for its references and a word for its bool.

**In cGame::render** retail sets a pointer to the object in the loop and passes it on in a register; a plain local compiles to
the same steps with other registers, so the source builds the object in place.

**Ends of the lists.** Retail never checks them. The host's lists are larger and checked (docs/port/RENDERER3D.md, "GB1
results").

## Members

**CellClipT**

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `pCell` | [O] const Cell* (nash::Cell); [U] the AddAll* walk the cell's lists (+0x20 instances, +0x24 patches, +0x28 typed objects) |
| 0x4 | `uVisMask` | [O]; [U] passed to the crossing tests (0: no test) |

**FrustumIntersector**

| Offset | Member | Evidence |
|---|---|---|
| 0x0000 | `occlusionman` | [O] (a reference); [R] ctor argument 2; [U] cOcclusionMan_updateView |
| 0x0004 | `camerabox` | [O] (a reference); [R] ctor argument 3; [U] func_00229F80, the callback |
| 0x0008 | `unk_0008` | no access (alignment of VFIntersect) |
| 0x0010 | `VFIntersect` | [O] name (On Tour: PSPFrustumAABBIntersector, 0x60); [R] ctor copies the graphics manager's view matrix (vtable slot 43) here; vu0_storeTwoMatrices loads it into VU0 memory |
| 0x0050 | `GFIntersect` | [O] name (PSPFrustumAABBIntersector there); [R] ctor copies GrMan + 0x5800 |
| 0x0090 | `world` | [O]; [R] ctor argument 4; [U] AddAllInstancesInside / AddAllPatchesInside / crossinginstance read its slot table (+0x20) |
| 0x0094 | `numcellsinside` | [O]; [R] ctor 0; [U] FrustumCallback appends |
| 0x0098 | `cellsinside` | [O]; [U] the ctor passes it to the AddAll*Inside |
| 0x1098 | `numcellscrossing` | [O]; [R] ctor 0 |
| 0x109C | `cellscrossing` | [O]; [U] the ctor passes it to the AddAll*Crossing |
| 0x209C | `numinstancesinside` | [O] [P]; [R] ctor 0; [U] crossinginstance, AddAllInstancesInside |
| 0x20A0 | `instancesinside` | [O] [P] |
| 0x40A0 | `numinstancescrossing` | [O] [P]; [R] ctor 0; [U] crossinginstance |
| 0x40A4 | `instancescrossing` | [O] [P] |
| 0x50A4 | `lastinstance` | [O]; [R] ctor 0; [U] the pending VU0 test (crossinginstance, AddAllInstancesCrossing) |
| 0x50A8 | `numpatchesinside` | [O] [P]; [R] ctor 0; [U] crossingpatch, AddAllPatchesInside |
| 0x50AC | `patchesinside` | [O] [P] |
| 0x70AC | `numpatchescrossing` | [O] [P]; [R] ctor 0; [U] crossingpatch |
| 0x70B0 | `patchescrossing` | [O] [P] |
| 0x78B0 | `lastpatch` | [O]; [R] ctor 0; [U] crossingpatch, AddAllPatchesCrossing |
| 0x78B4 | `numfogvolumesinside` | [O] [P]; [R] ctor 0; [U] crossingfogvolume, AddAllTypedInside |
| 0x78B8 | `fogvolumesinside` | [O] [P] |
| 0x7AB8 | `lastfogvolume` | [O]; [R] ctor 0; [U] crossingfogvolume, AddAllTypedCrossing |
| 0x7ABC | `numfogvolumescrossing` | [O] [P]; [R] ctor 0; [U] crossingfogvolume |
| 0x7AC0 | `fogvolumescrossing` | [O] [P] |
| 0x7BC0 | `numlighthalosinside` | [O] [P]; [R] ctor 0; [U] AddAllTypedCrossing / AddAllTypedInside (type 8) |
| 0x7BC4 | `lighthalosinside` | [O] [P] |
| 0x7FC4 | `numlighthaloscrossing` | [O] [P]; [R] ctor 0 |
| 0x7FC8 | `lighthaloscrossing` | [O] [P] |
| 0x81C8 | `unk_81C8` | no access (tail padding to the 16-byte alignment) |
| 0x81C8 | `pendingTestResult` | not on the PS2 (tail padding there): the VU0 crossing test's result for the pending object (last*), which the PS2 keeps in VU0's vi1 until the next crossing* call reads it (include/vu0prog.h) |

**FrustumCallback**

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `intersector` | [O] FrustumIntersector&; [U] the cell lists it appends to |
| 0x4 | `occlusionman` | [O] cOcclusionMan&; [U] the occlusion views the cell sphere is tested against |
| 0x8 | `vismask_` | [O]; [U] the views still to test (bits) |
| 0xC | `insidefrustum_` | [O] bool (a word); [U] set when the parent cell is wholly inside |
