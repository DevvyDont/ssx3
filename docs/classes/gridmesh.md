# cPS2GridMesh (include/render/ps2gridmesh.h): where the names and the types come from

0x1CC bytes: cPS2GraphicsMan::CreateGridMesh's allocation "cPS2GridMesh". cGridMesh and cGarbageMan are On Tour's classes, and
cPSPGridMesh its twin of this one: its member names are used where the role is the same. EA's file is not known; retail's
code is in render/ps2graphicsman, so ps2gridmesh.h is our choice.

**Sources.** *[R]* retail's constructor and destructors and the allocation. *[P]* the July 2003 preview. *[U]* how retail code uses the
field. *[O]* SSX On Tour's debug data. A name with no source given is ours.

| Struct | Offset | Member | Evidence |
|---|---|---|---|
| tGridMeshStrip | 0x0 | `mNumVerts` | (name ours) [U] layOutPackets stores the vertices per strip |
| tGridMeshStrip | 0x4 | `mPositions` | [U] cPS2GridMesh::Update / Update2: cPS2GridMesh::storePosition writes the scaled positions |
| tGridMeshStrip | 0x8 | `mUVs` | [U] cPS2GridMesh::Update: cPS2GridMesh::storeUV writes the fixed-point u, v |
| tGridMeshStrip | 0xC | `mColours` | [U] cPS2GridMesh::Update: cPS2GridMesh::storeColour writes the 16-bit colours |
| tGridMeshBatch | 0x0 | `mSize` | [U] cPS2GridMesh::splitIntoBatches: its size estimate (below 219) |
| tGridMeshBatch | 0x4 | `mNumStrips` | [U] cPS2GridMesh::splitIntoBatches counts, layOutPackets reads |
| tGridMeshBatch | 0x8 | `mNumVerts` | [U] the same |
| cPS2GridMesh | 0x008 | `unk_008` | never accessed by the class's code |
| cPS2GridMesh | 0x00C | `mBatches` | (name ours) [U] cPS2GridMesh::splitIntoBatches builds the table, layOutPackets reads it |
| cPS2GridMesh | 0x18C | `mNumBatches` | (name ours) [U] cPS2GridMesh::splitIntoBatches counts, layOutPackets reads it |
| cPS2GridMesh | 0x190 | `m_iWidth` | [O] cPSPGridMesh::m_iWidth (an int there); [R] the ctor's width (sh); [U] the Update loops (lhu) |
| cPS2GridMesh | 0x192 | `m_iHeight` | [O] cPSPGridMesh::m_iHeight; [R] the ctor's height (sh) |
| cPS2GridMesh | 0x194 | `mScale` | (name ours) the scale: [R] 20000.0; [P][U] SetScale(scale) stores it; Render1 reads it |
| cPS2GridMesh | 0x198 | `mPosToShort` | (name ours) the position-to-short factor: [R] 32767 / 20000; [P][U] SetScale stores 32767 / scale; cPS2GridMesh::storePosition multiplies positions by it |
| cPS2GridMesh | 0x19C | `m_pMem` | [O] cPSPGridMesh::m_pMem; [R] the one "GridMeshMem" allocation (2 packet buffers + 2 strip tables); [P] 0x19C; [U] the dtor frees it |
| cPS2GridMesh | 0x1A0 | `mScreenBuffer` | (name ours) the index of the buffer on screen: [R] -1; [U] Update* fill the other one (index == 0); Render1 swaps it when m_bUpdate is set |
| cPS2GridMesh | 0x1A4 | `m_bUpdate` | [O] cPSPGridMesh::m_bUpdate (bool; a word here); [R] 0; [U] Update* set it, Render1 clears it |
| cPS2GridMesh | 0x1A8 | `mPacketQuadwords` | (name ours) one buffer's packet size in quadwords: [U] cPS2GridMesh::splitIntoBatches stores it, layOutPackets reads it |
| cPS2GridMesh | 0x1AC | `mPacketBuffer` | (name ours) the two packet buffers: [R] m_pMem and m_pMem + size |
| cPS2GridMesh | 0x1B4 | `mStripTable` | (name ours) the two strip tables (one tGridMeshStrip per strip); [R] after the buffers; [U] Update* write through [index] |
| cPS2GridMesh | 0x1BC | `m_iNumStrip` | [O] cPSPGridMesh::m_iNumStrip; [R] height - 1; [U] the Update loops |
| cPS2GridMesh | 0x1C0 | `m_iStripLen` | [O] cPSPGridMesh::m_iStripLen; [R] 2 * width |
| cPS2GridMesh | 0x1C4 | `m_pGfxMan` | [O] cPSPGridMesh::m_pGfxMan; [R] the ctor's graphics manager; [U] Render1 |
| cPS2GridMesh | 0x1C8 | `mbOK` | [O] cPSPGridMesh::mbOK (bool; a word here); [R] 1 when the allocation succeeded, else 0; [P] IsOk__12cPS2GridMesh (lw 0x1C8) |
