/**
 * @file gridmesh.cpp
 * cPCGridMesh: the grid meshes (flags, flexible bridges) on the CPU, drawn through chain 3's strip path.
 *
 * cPS2GridMesh (render/particle.cpp) keeps a width x height vertex grid as height - 1 strips of 2 x width vertices
 * (row i and row i + 1 alternately), double-buffered as VIF packets: positions as shorts (x mPosToShort), colours
 * RGBA 5551 (cPS2GridMesh::storeColour: clamp(c, 0, 1) x 32, at most 31; alpha 1 bit), UVs x 4096. Render (slot 8)
 * sets program 3 and the texture in the current draw state and calls the packet with the mesh matrix and the
 * texture matrix (flags 0x22 with one, else 0x20) on the model kernel (unlit: the V4-5 colours, 5-bit channel << 3).
 * This keeps the same values in floats and, at Render, sends each strip through addStrip with the vertices in world
 * space ([G]: no short quantisation; the texture matrix applied to (u, v, 0, 1) as the kernel's texgen would).
 */

#include <string.h>

#include "pcgraphicsman.h"
#include "gfxslots.h"
#include "charcache.h"                 // GfxFrameAlloc, GfxNowMs
#include "placementnew.h"
#include "render/2drender.h"
#include "render/ps2gridmesh.h"
#include "world/worldrecords.h"

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);

namespace {

/** cGridMesh on the PC: one allocation holds the object and its float grid (positions, UVs) and colours. */
class cPCGridMesh : public cGridMesh {
public:
    /** A @p width x @p height grid for @p gm, its arrays at @p data (zeroed by the caller). */
    cPCGridMesh(cPCGraphicsMan* gm, int width, int height, char* data)
        : mGm(gm), mWidth(width), mHeight(height)
    {
        int n = width * height;
        mPos = (float*)data;
        mUv = mPos + n * 3;
        mRgba = (unsigned char*)(mUv + n * 2);
    }
    virtual ~cPCGridMesh() {}
    virtual int IsOk() { return 1; }
    /** Update (slot 3): positions only. */
    virtual void Update(t3Vector* verts) { setPositions((const float*)verts); }
    /** Update (slot 4): UVs only. */
    virtual void Update(t2Vector* uvs) { memcpy(mUv, uvs, (size_t)count() * 2 * sizeof(float)); }
    /** Update (slot 5): positions and colours (tARGB: A, R, G, B floats). */
    virtual void Update(t3Vector* verts, tARGB* colours)
    {
        setPositions((const float*)verts);
        setColours((const float*)colours);
    }
    /** Update (slot 6): positions (3 floats), colours (A, R, G, B) and UVs (2 floats) per vertex. */
    virtual void Update(float* verts, float* colors, float* uvs)
    {
        setPositions(verts);
        setColours(colors);
        memcpy(mUv, uvs, (size_t)count() * 2 * sizeof(float));
    }
    /** Render (slot 7): the texture of the material block's first material, as cPS2GridMesh::Render. */
    virtual void Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                        const t4Matrix* texMatrix)
    {
        Render(meshMatrix, materialBlock->GetMaterialRecordList()[0]->m_sTexture, texMatrix);
    }
    /** Render (slot 8): the strips with texture @p texId (cPCGraphicsMan::renderGridMesh). */
    virtual void Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix)
    {
        mGm->renderGridMesh(mPos, mUv, mRgba, mWidth, mHeight, meshMatrix, texId, texMatrix);
    }

private:
    int count() const { return mWidth * mHeight; }
    void setPositions(const float* p) { memcpy(mPos, p, (size_t)count() * 3 * sizeof(float)); }
    /** storeColour's RGBA 5551 as the V4-5 UNPACK expands it: each channel (5 bits) << 3, alpha 0x80 or 0. */
    void setColours(const float* argb)
    {
        for (int i = 0; i < count(); i++, argb += 4) {
            for (int k = 0; k < 3; k++) {
                float c = argb[k + 1];
                c = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
                int q = (int)(c * 32.0f);
                mRgba[i * 4 + k] = (unsigned char)((q > 31 ? 31 : q) << 3);
            }
            mRgba[i * 4 + 3] = argb[0] > 0.0f ? 0x80 : 0;
        }
    }

    cPCGraphicsMan* mGm;
    int mWidth, mHeight;
    float* mPos;                    ///< width x height x (x, y, z), object space
    float* mUv;                     ///< width x height x (u, v)
    unsigned char* mRgba;           ///< width x height x RGBA (GS: 0x80 = 1.0)
};

}  // namespace

int GfxGridMeshBytes(int width, int height)
{
    return (((int)sizeof(cPCGridMesh) + 15) & ~15) + width * height * (5 * (int)sizeof(float) + 4);
}

/**
 * CreateGridMesh (slot 76): a cPCGridMesh in one game allocation with memory type @p memtype. It stays in the game's
 * heap (round N0E): all it keeps is the game's vertices and the renderer singleton's address, so a rollback restores
 * it with the game, as the PS2's cPS2GridMesh.
 */
cGridMesh* cPCGraphicsMan::CreateGridMesh(int width, int height, int memtype)
{
    GFX_SLOT("CreateGridMesh", "%d, %d, 0x%x", width, height, memtype);
    if (width < 1 || height < 1)
        return cNullGraphicsMan::CreateGridMesh(width, height, memtype);
    int head = ((int)sizeof(cPCGridMesh) + 15) & ~15;
    int bytes = GfxGridMeshBytes(width, height);
    char* mem = (char*)cMemMan_alloc(bytes, "PCGridMesh", (unsigned int)memtype, 0);
    if (!mem)
        return 0;
    memset(mem + head, 0, (size_t)(bytes - head));
    return new (mem) cPCGridMesh(this, width, height, mem + head);
}

/**
 * cPS2GridMesh::Render's draw: program 3 and texture @p texId in the current draw state (kept, as on the PS2), then
 * height - 1 strips of 2 x width vertices (row i, row i + 1 alternately) through the mesh matrix into world space,
 * the UVs through @p texMatrix when given, and the 5551 colours.
 */
void cPCGraphicsMan::renderGridMesh(const float* pos, const float* uv, const unsigned char* rgba, int width,
                                    int height, const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix)
{
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0xC0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    ds->m_textureState.m_texid[0] = (short)texId;
    if (!GfxEffectsEnabled() || !meshMatrix || width < 2 || height < 2)
        return;
    double t0 = GfxNowMs();
    tBxVertex* strip = (tBxVertex*)GfxFrameAlloc(2 * width * (int)sizeof(tBxVertex));
    if (!strip)
        return;
    const t4Matrix& m = *meshMatrix;
    static int sTint = -1;                      // debug: SSX3_GRID_TINT draws the meshes magenta, to find them
    if (sTint < 0)
        sTint = GfxGetEnv("SSX3_GRID_TINT") ? 1 : 0;
    for (int i = 0; i + 1 < height; i++) {
        for (int j = 0; j < width; j++)
            for (int r = 0; r < 2; r++) {
                int s = (i + r) * width + j;
                const float* p = pos + s * 3;
                tBxVertex& v = strip[j * 2 + r];
                v.p.x = p[0] * m.row[0].x + p[1] * m.row[1].x + p[2] * m.row[2].x + m.row[3].x;
                v.p.y = p[0] * m.row[0].y + p[1] * m.row[1].y + p[2] * m.row[2].y + m.row[3].y;
                v.p.z = p[0] * m.row[0].z + p[1] * m.row[1].z + p[2] * m.row[2].z + m.row[3].z;
                v.p.w = 1.0f;
                float u = uv[s * 2], w = uv[s * 2 + 1];
                if (texMatrix) {
                    const t4Matrix& t = *texMatrix;
                    v.u = u * t.row[0].x + w * t.row[1].x + t.row[3].x;
                    v.v = u * t.row[0].y + w * t.row[1].y + t.row[3].y;
                } else {
                    v.u = u, v.v = w;
                }
                v.one = 1.0f, v.pad = 0.0f;
                v.r = rgba[s * 4], v.g = rgba[s * 4 + 1], v.b = rgba[s * 4 + 2], v.a = rgba[s * 4 + 3];
                if (sTint)
                    v.r = 255, v.g = 0, v.b = 255, v.a = 0x80;
            }
        if (addStrip(strip, 2 * width))
            mStats.mGridTris += 2 * width - 2;
    }
    mStats.mGridMeshes++;
    mStats.mEffectMs += GfxNowMs() - t0;
}
