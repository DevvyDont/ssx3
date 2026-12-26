#ifndef RENDER_PS2GRIDMESH_H
#define RENDER_PS2GRIDMESH_H
#pragma interface

// cPS2GridMesh: a grid of vertices that the game moves every frame, such as a flag or a flexible bridge, drawn as a
// strip between each two rows. Its packets are laid out once; an update writes only the vertices, into the buffer that
// is not on the screen.
//
// Where the names come from, member by member: docs/classes/gridmesh.md.

#include "layout.h"
#include "vtable.h"
#include "render/garbageman.h"

struct cPS2GraphicsMan;
struct t2Vector;
struct t3Vector;
struct t4Matrix;
struct tARGB;
struct tMaterialBlockRecord;

// What every platform's grid mesh can do.
struct cGridMesh : cGarbageMan {
    virtual ~cGridMesh();
    virtual int IsOk() = 0;
    virtual void Update(t3Vector* verts) = 0;
    virtual void Update(t2Vector* uvs) = 0;
    virtual void Update(t3Vector* verts, tARGB* colours) = 0;
    virtual void Update(float* verts, float* colors, float* uvs) = 0;
    virtual void Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                        const t4Matrix* texMatrix) = 0;
    virtual void Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix) = 0;
    virtual void SetScale(float range);
};

CHECK_SIZE(cGridMesh, 0x008);
RETAIL_VTABLE_ALIAS("_vt$9cGridMesh", "cGridMesh_vtbl")

// Texture coordinates, 4096 for 1.
struct sShortUV {
    short u;
    short v;
};

// Where a strip's vertices are in a buffer.
struct tGridMeshStrip {
    int mNumVerts;                  // 0x0
    short* mPositions;              // 0x4  three to a vertex
    sShortUV* mUVs;                 // 0x8
    unsigned short* mColours;       // 0xC  5 bits each and 1 of alpha
};

CHECK_OFFSET(tGridMeshStrip, mPositions, 0x4);
CHECK_OFFSET(tGridMeshStrip, mUVs, 0x8);
CHECK_OFFSET(tGridMeshStrip, mColours, 0xC);
CHECK_SIZE(tGridMeshStrip, 0x10);

// The strips that go to VU1 together.
struct tGridMeshBatch {
    int mSize;                      // 0x0  what it takes of VU1's memory, in quadwords
    int mNumStrips;                 // 0x4
    int mNumVerts;                  // 0x8
};

CHECK_SIZE(tGridMeshBatch, 0xC);

struct t2Vector;
struct t3Vector;
struct tMaterialBlockRecord;

struct cPS2GridMesh : cGridMesh {
    // cGridMesh and the vtable pointer: 0x000 to 0x007
    int unk_008;                    // 0x008
    tGridMeshBatch mBatches[32];    // 0x00C
    int mNumBatches;                // 0x18C
    unsigned short m_iWidth;        // 0x190  in vertices
    unsigned short m_iHeight;       // 0x192
    float mScale;                   // 0x194  how far the vertices may be from the middle
    float mPosToShort;              // 0x198  32767 / mScale
    char* m_pMem;                   // 0x19C  the two buffers and the two strip tables
    int mScreenBuffer;              // 0x1A0  which buffer is on the screen; -1 before the first update
    int m_bUpdate;                  // 0x1A4  the other was filled since the last draw
    int mPacketQuadwords;           // 0x1A8  a buffer's size
    char* mPacketBuffer[2];         // 0x1AC
    tGridMeshStrip* mStripTable[2]; // 0x1B4
    int m_iNumStrip;                // 0x1BC
    int m_iStripLen;                // 0x1C0
    cPS2GraphicsMan* m_pGfxMan;     // 0x1C4
    int mbOK;                       // 0x1C8  0: there was no memory for it

    cPS2GridMesh(int width, int height, cPS2GraphicsMan* graphicsMan, unsigned int memType);

    virtual ~cPS2GridMesh();
    virtual int IsOk();
    virtual void Update(t3Vector* verts);
    virtual void Update(t2Vector* uvs);
    virtual void Update(t3Vector* verts, tARGB* colours);
    virtual void Update(float* verts, float* colors, float* uvs);
    virtual void Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                        const t4Matrix* texMatrix);
    virtual void Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix);
    virtual void SetScale(float range);

    void storePosition(short* out, int i, t3Vector* src);
    void storeColour(unsigned short* buf, int idx, const float* colour);
    void storeUV(sShortUV* dst, int idx, float* src);
    int splitIntoBatches(int numStrips, int stripLen);
    void layOutPackets(int numStrips, int stripLen, tGridMeshStrip* strips, char* buffer);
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
