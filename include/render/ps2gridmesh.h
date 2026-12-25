#ifndef RENDER_PS2GRIDMESH_H
#define RENDER_PS2GRIDMESH_H
#pragma interface

// cPS2GridMesh: the PS2 grid mesh - a width x height grid of vertices drawn as height - 1 triangle strips from
// prebuilt VIF/GIF packets, double-buffered (Update* fills the buffer not on screen, Render swaps). Flags (cFlagSet)
// and flexible bridges (cFlexBridgeNode) create theirs with cPS2GraphicsMan::CreateGridMesh(width, height, memtype)
// and free them with cGraphicsMan::DeleteGridMesh. It implements the abstract cGridMesh (On Tour: size 0x8, a
// cGarbageMan; IsOk, Update x4, Render x2 pure, SetScale(float) empty).
// EA's source file is not known (the preview names no grid-mesh path; On Tour keeps its PSP twin cPSPGridMesh in
// render/all_in_one_render.cpp); retail: splat unit render/ps2graphicsman (ctor 0x00385138 .. Render1 0x00385C10 and
// the
// packet helpers to 0x00386128) and two inline copies in render/all_in_one_render (IsOk 0x00396108, SetScale
// 0x00396110, and
// cGridMesh::SetScale 0x00394B68). ps2gridmesh.h is our choice (render/particle.h is the emitters' header).
//
// Size 0x1CC: [R] cPS2GraphicsMan_CreateGridMesh: cMemMan_alloc(0x1CC, "cPS2GridMesh", memtype) +
// cPS2GridMesh_cPS2GridMesh(p, width, height, this, memtype); the last field (+0x1C8, IsOk) ends at 0x1CC.
// Bases: cGridMesh (0x8) <- cGarbageMan (0x8: mNext at 0x0, the vptr at 0x4: cGarbageMan declares the virtual dtor;
// On Tour class cGarbageMan { cGarbageMan* mNext; }), written out inline. Vtables: cPS2GridMesh_vtbl (D_00493208, 9
// slots: 1 dtor, 2 IsOk, 3 Update(t3Vector*), 4 Update(t2Vector*), 5 Update(t3Vector*, tARGB*), 6 Update(vert, rgb, uv),
// 7 Render(BMat, material, TexMat), 8 Render(BMat, texid, TexMat), 9 SetScale); cGridMesh's cGridMesh_vtbl (dtor, 7 x
// __pure_virtual, SetScale) and cGarbageMan's cGarbageMan_vtbl (dtor) are restored by the base destructor.
//
// Real C++ classes (`#pragma interface`; the equates bind g++'s vtable names to the retail tables). Tags:
//   [R] retail's constructor cPS2GridMesh_cPS2GridMesh, destructors _$_12cPS2GridMesh / _$_9cGridMesh;
//   [P] the preview's out-of-line inlines IsOk__12cPS2GridMesh (lw 0x1C8) and SetScale__12cPS2GridMeshf (0x194, 0x198);
//       tools/layout_xlate.py: preview == retail at 0x4, 0x194, 0x198, 0x19C, 0x1C8;
//   [U] how retail code uses the field (Update / Update1..3, Render1, the packet helpers
//       cPS2GridMesh_splitIntoBatches / layOutPackets /
//       cPS2GridMesh_storePosition);
//   [O] On Tour's DWARF: cGarbageMan::mNext; cPSPGridMesh (the PSP twin of this class: m_pGfxMan, m_pMem, m_iWidth,
//       m_iHeight, m_iNumStrip, m_iStripLen, m_bUpdate, mbOK) - names used where the retail role is the same; its
//       offsets do not apply.

#include "layout.h"
#include "vtable.h"
#include "render/garbageman.h"

struct cPS2GraphicsMan;
struct t2Vector;
struct t3Vector;
struct t4Matrix;
struct tARGB;
struct tMaterialBlockRecord;

// The abstract base (On Tour class cGridMesh, size 0x8; no data of its own).
struct cGridMesh : cGarbageMan {
    // inherited from cGarbageMan (0x0-0x7): mNext (no retail access seen; no ctor writes it), the vptr (0x4: [R]
    // _$_9cGridMesh stores cGarbageMan's vtable cGarbageMan_vtbl before delete)

    // The virtuals, in retail slot order (cGridMesh_vtbl: the destructor, 7 x __pure_virtual, SetScale).
    virtual ~cGridMesh();
    virtual int IsOk() = 0;
    virtual void Update(t3Vector* verts) = 0;
    virtual void Update(t2Vector* uvs) = 0;
    virtual void Update(t3Vector* verts, tARGB* colours) = 0;
    virtual void Update(float* verts, float* colors, float* uvs) = 0;
    virtual void Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                        const t4Matrix* texMatrix) = 0;
    virtual void Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix) = 0;
    virtual void SetScale(float range) __asm__("cGridMesh_SetScale__FPv");
};

CHECK_SIZE(cGridMesh, 0x008);
RETAIL_VTABLE_ALIAS("_vt$9cGridMesh", "cGridMesh_vtbl")

// A vertex's fixed-point texture coordinates (u, v times 4096; name ours). [U] cPS2GridMesh_storeUV writes them.
struct sShortUV {
    short u;
    short v;
};

// One strip of a cPS2GridMesh buffer's strip table (0x10; name ours): where the strip's vertex attributes sit in its
// packet buffer. [R] layOutPackets lays the table out; [U] the Update functions write the attributes through it.
struct tGridMeshStrip {
    int mNumVerts;                  // 0x0 (name ours) [U] layOutPackets stores the vertices per strip
    short* mPositions;              // 0x4 [U] cPS2GridMesh_Update / Update2: cPS2GridMesh_storePosition writes the scaled positions
    sShortUV* mUVs;                 // 0x8 [U] cPS2GridMesh_Update1: cPS2GridMesh_storeUV writes the fixed-point u, v
    unsigned short* mColours;       // 0xC [U] cPS2GridMesh_Update2: cPS2GridMesh_storeColour writes the 16-bit colours
};

CHECK_OFFSET(tGridMeshStrip, mPositions, 0x4);
CHECK_OFFSET(tGridMeshStrip, mUVs, 0x8);
CHECK_OFFSET(tGridMeshStrip, mColours, 0xC);
CHECK_SIZE(tGridMeshStrip, 0x10);

// One batch of a cPS2GridMesh's strips, sent to the VU in one go (0xC; name ours).
struct tGridMeshBatch {
    int mSize;                      // 0x0 [U] cPS2GridMesh_splitIntoBatches: its size estimate (below 219)
    int mNumStrips;                 // 0x4 [U] cPS2GridMesh_splitIntoBatches counts, layOutPackets reads
    int mNumVerts;                  // 0x8 [U] the same
};

CHECK_SIZE(tGridMeshBatch, 0xC);

struct t2Vector;
struct t3Vector;
struct tMaterialBlockRecord;

struct cPS2GridMesh : cGridMesh {
    // inherited from cGridMesh (0x0-0x7): mNext (no retail access seen), the vptr (0x4: [R] ctor / dtor store
    // cPS2GridMesh_vtbl; [P] 0x4; [U] CreateGridMesh calls slot 2)
    int unk_008;                    // 0x008 never accessed by the class's code
    tGridMeshBatch mBatches[32];    // 0x00C (name ours) [U] cPS2GridMesh_splitIntoBatches builds the table,
                                    //       layOutPackets reads it
    int mNumBatches;                // 0x18C (name ours) [U] cPS2GridMesh_splitIntoBatches counts, layOutPackets
                                    //       reads it
    unsigned short m_iWidth;        // 0x190 [O] cPSPGridMesh::m_iWidth (an int there); [R] the ctor's width (sh); [U] the
                                    //       Update loops (lhu)
    unsigned short m_iHeight;       // 0x192 [O] cPSPGridMesh::m_iHeight; [R] the ctor's height (sh)
    float mScale;                   // 0x194 (name ours) the scale: [R] 20000.0; [P][U] SetScale(scale) stores it;
                                    //        Render1 reads it
    float mPosToShort;              // 0x198 (name ours) the position-to-short factor: [R] 32767 / 20000; [P][U]
                                    //        SetScale stores 32767 / scale; cPS2GridMesh_storePosition multiplies positions by it
    char* m_pMem;                   // 0x19C [O] cPSPGridMesh::m_pMem; [R] the one "GridMeshMem" allocation (2 packet
                                    //       buffers + 2 strip tables); [P] 0x19C; [U] the dtor frees it
    int mScreenBuffer;              // 0x1A0 (name ours) the index of the buffer on screen: [R] -1; [U] Update* fill the
                                    //        other one (index == 0); Render1 swaps it when m_bUpdate is set
    int m_bUpdate;                  // 0x1A4 [O] cPSPGridMesh::m_bUpdate (bool; a word here); [R] 0; [U] Update* set it,
                                    //       Render1 clears it
    int mPacketQuadwords;           // 0x1A8 (name ours) one buffer's packet size in quadwords: [U]
                                    //       cPS2GridMesh_splitIntoBatches stores it, layOutPackets reads it
    char* mPacketBuffer[2];         // 0x1AC (name ours) the two packet buffers: [R] m_pMem and m_pMem + size
    tGridMeshStrip* mStripTable[2]; // 0x1B4 (name ours) the two strip tables (one tGridMeshStrip per strip); [R] after
                                    //        the buffers; [U] Update* write through [index]
    int m_iNumStrip;                // 0x1BC [O] cPSPGridMesh::m_iNumStrip; [R] height - 1; [U] the Update loops
    int m_iStripLen;                // 0x1C0 [O] cPSPGridMesh::m_iStripLen; [R] 2 * width
    cPS2GraphicsMan* m_pGfxMan;     // 0x1C4 [O] cPSPGridMesh::m_pGfxMan; [R] the ctor's graphics manager; [U] Render1
    int mbOK;                       // 0x1C8 [O] cPSPGridMesh::mbOK (bool; a word here); [R] 1 when the allocation
                                    //       succeeded, else 0; [P] IsOk__12cPS2GridMesh (lw 0x1C8)

    cPS2GridMesh(int width, int height, cPS2GraphicsMan* graphicsMan, unsigned int memType)
        __asm__("cPS2GridMesh_cPS2GridMesh");

    // The cGridMesh virtuals it implements (cPS2GridMesh_vtbl, slots 1-9).
    virtual ~cPS2GridMesh();
    virtual int IsOk() __asm__("cPS2GridMesh_IsOk__FPv");
    virtual void Update(t3Vector* verts) __asm__("cPS2GridMesh_Update");
    virtual void Update(t2Vector* uvs) __asm__("cPS2GridMesh_Update1");
    virtual void Update(t3Vector* verts, tARGB* colours) __asm__("cPS2GridMesh_Update2");
    virtual void Update(float* verts, float* colors, float* uvs) __asm__("cPS2GridMesh_Update3");
    virtual void Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                        const t4Matrix* texMatrix) __asm__("cPS2GridMesh_Render");
    virtual void Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix)
        __asm__("cPS2GridMesh_Render1");
    virtual void SetScale(float range) __asm__("cPS2GridMesh_SetScale");

    // Methods bound to their retail symbols by asm labels.
    void storePosition(short* out, int i, t3Vector* src) __asm__("cPS2GridMesh_storePosition");
    void storeColour(unsigned short* buf, int idx, const float* colour) __asm__("cPS2GridMesh_storeColour");
    void storeUV(sShortUV* dst, int idx, float* src) __asm__("cPS2GridMesh_storeUV");
    void layOutPackets(int numStrips, int stripLen, tGridMeshStrip* strips, char* buffer)
        __asm__("func_00386128");   // (name ours)
};

CHECK_OFFSET(cPS2GridMesh, unk_008, 0x008);
CHECK_OFFSET(cPS2GridMesh, mBatches, 0x00C);
CHECK_OFFSET(cPS2GridMesh, mNumBatches, 0x18C);
CHECK_OFFSET(cPS2GridMesh, m_iWidth, 0x190);
CHECK_OFFSET(cPS2GridMesh, m_iHeight, 0x192);
CHECK_OFFSET(cPS2GridMesh, mScale, 0x194);
CHECK_OFFSET(cPS2GridMesh, mPosToShort, 0x198);
CHECK_OFFSET(cPS2GridMesh, m_pMem, 0x19C);
CHECK_OFFSET(cPS2GridMesh, mScreenBuffer, 0x1A0);
CHECK_OFFSET(cPS2GridMesh, m_bUpdate, 0x1A4);
CHECK_OFFSET(cPS2GridMesh, mPacketQuadwords, 0x1A8);
CHECK_OFFSET(cPS2GridMesh, mPacketBuffer, 0x1AC);
CHECK_OFFSET(cPS2GridMesh, mStripTable, 0x1B4);
CHECK_OFFSET(cPS2GridMesh, m_iNumStrip, 0x1BC);
CHECK_OFFSET(cPS2GridMesh, m_iStripLen, 0x1C0);
CHECK_OFFSET(cPS2GridMesh, m_pGfxMan, 0x1C4);
CHECK_OFFSET(cPS2GridMesh, mbOK, 0x1C8);
CHECK_SIZE(cPS2GridMesh, 0x1CC);
RETAIL_VTABLE_ALIAS("_vt$12cPS2GridMesh", "cPS2GridMesh_vtbl")

#endif /* RENDER_PS2GRIDMESH_H */
