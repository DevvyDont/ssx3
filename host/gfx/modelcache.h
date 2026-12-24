// Host platform layer: plat/gfx, the PC renderer's world model cache (round S3; docs/port/RENDERER3D.md §2 / §3.1,
// docs/port/MODELS.md §2-6). Never compiled by the PS2 build.
//
// The stream's model and instance records keep their PS2 form (the world, collision and object code read them); the
// renderer converts them once, when cPCChunkResolve (chunkresolve.h) sees them resolved, and drops them when the
// stream unresolves them:
//   - a model (tModelRecord) becomes one sGfxModelMesh: every mesh context of its hierarchy decoded from the patched
//     DMA chain at m_pDmaData + the context's offset (the VIF UNPACKs of each batch: strip lengths, texture
//     coordinates, positions, normals), the GIF strips cut into triangle lists (alternate winding, zero-area
//     triangles dropped, as tools/pc/model_convert.py), keyed by the record's address;
//   - an instance (tInstanceRecord) becomes sGfxInstanceColours: the prelit RGBA5551 colours of its own chains (the
//     instance's DMA data + the same context offsets), per vertex in the model mesh's order, keyed by the instance's
//     DMA data address (RenderModel draws an unlit instance with its own chain).
// A record drawn before it was converted (or after its memory was reused for another) is converted at the draw
// ("late"). Entries the stream unresolves wait for the end of the frame (EndFrame): the frame's records point into
// them. SSX3_GFX_STATS logs the counts.
#ifndef HOST_GFX_MODELCACHE_H
#define HOST_GFX_MODELCACHE_H

#include "gfxdraw.h"

struct tModelRecord;
struct tInstanceRecord;

/** One mesh context (a sub-mesh: one material) of a converted model. */
struct sGfxModelContext {
    int mFirstVertex;           ///< into sGfxModelMesh::mVertices
    int mNumVertices;
    int mFirstIndex;            ///< into sGfxModelMesh::mIndices (indices relative to mFirstVertex)
    int mNumIndices;
    short mMaterial;            ///< index into the model's material block (sMeshCtx: +0x0)
    unsigned short mFlags;      ///< the context flags (+0x2; bit 3: depth-sorted, bits 1-2: a pass-2 context)
};

/** A converted tModelRecord: its contexts in hierarchy order (mesh i's are mFirstContext[i] .. [i + 1] - 1). */
struct sGfxModelMesh {
    const void* mSource;        ///< the tModelRecord
    unsigned int mId;           ///< its m_RID
    int mNumMeshes;             ///< hierarchy entries
    int* mFirstContext;         ///< mNumMeshes + 1 entries
    sGfxModelContext* mContexts;
    int mNumContexts;
    sGfxModelVertex* mVertices;
    int mNumVertices;
    unsigned short* mIndices;
    int mNumIndices;
    int mBadBatches;            ///< batches whose UNPACKs did not add up (skipped)
};

/** A converted instance's prelit colours: 4 bytes (R, G, B, A as the VIF expands RGBA5551) per model vertex. */
struct sGfxInstanceColours {
    const void* mDmaBase;       ///< the instance's DMA data (the key)
    const void* mModel;         ///< the tModelRecord whose vertex order they follow
    unsigned int mModelId;
    unsigned char* mRgba;       ///< mNumVertices x 4, or 0 when the chains did not match the model
    int mNumVertices;
};

class cPCModelCache {
public:
    /** Conversion counts since the start (mLive* and mRetired are current). */
    struct sStats {
        int mModelsBuilt;           ///< models converted at resolve
        int mModelsLate;            ///< converted at a draw (no entry, or a stale one)
        int mModelsStale;           ///< entries whose record changed under the same address (rebuilt)
        int mModelsFreed;
        int mModelsUnknown;         ///< unresolves of a model with no entry
        int mLiveModels, mPeakModels;
        int mColoursBuilt, mColoursLate, mColoursStale, mColoursFreed, mColoursUnknown;
        int mLiveColours, mPeakColours;
        int mColourMismatch;        ///< instances whose chains' vertex counts differ from the model's (drawn white)
        int mBadBatches;            ///< undecodable batches (all models)
        int mRetired;               ///< entries unresolved this frame, freed at its end
        int mLiveVertices;          ///< vertices in the live models
    };

    /** The cache (made at the first use; host heap). */
    static cPCModelCache& Get();

    /** The stream resolved @p model (pointers fixed, chains patched): converts it. */
    void ModelResolved(const tModelRecord* model);
    /** The stream is about to free @p model: its mesh is freed at the end of the frame. */
    void ModelUnresolved(const tModelRecord* model);
    /** The stream resolved @p instance: converts its colours when its model is resolved (else at the first draw). */
    void InstanceResolved(const tInstanceRecord* instance);
    /** The stream is about to free @p instance: its colours are freed at the end of the frame. */
    void InstanceUnresolved(const tInstanceRecord* instance);

    /** @p model's mesh, converted now when there is none (or the entry is stale). */
    const sGfxModelMesh* Mesh(const tModelRecord* model);
    /** @p instance's colours for its model's mesh @p mesh (converted now when needed), or 0 without DMA data. */
    const sGfxInstanceColours* Colours(const tInstanceRecord* instance, const sGfxModelMesh* mesh);

    /** The frame is drawn: frees the entries unresolved during it. */
    void EndFrame();
    const sStats& Stats() const { return mStats; }

private:
    enum { kBuckets = 4096 };
    struct sModelEntry {
        sGfxModelMesh mMesh;
        sModelEntry* mNext;
    };
    struct sColourEntry {
        sGfxInstanceColours mColours;
        sColourEntry* mNext;
    };
    cPCModelCache();
    static unsigned int bucketOf(const void* key);
    sModelEntry* findModel(const void* model) const;
    sColourEntry* findColours(const void* dmaBase) const;
    sModelEntry* buildModel(const tModelRecord* model);
    sColourEntry* buildColours(const tInstanceRecord* instance, const sGfxModelMesh* mesh);
    void retireModel(const void* model);
    void retireColours(const void* dmaBase);

    sModelEntry* mModels[kBuckets];
    sColourEntry* mColours[kBuckets];
    sModelEntry* mRetiredModels;
    sColourEntry* mRetiredColours;
    sModelEntry* mOldModels[3];     ///< round F1 (GfxPaceKeepFrames): the last frames' retired entries, then freed
    sColourEntry* mOldColours[3];
    sStats mStats;
};

/**
 * GetMeshQuad from the cache (cPS2GraphicsMan::GetMeshQuad, render/ps2graphicsman.cpp): the first four vertices of the
 * first
 * context of hierarchy mesh @p mesh of @p instance's model, as the PS2 reads them from the packets: positions int16 x
 * vertex scale / 32767, texture coordinates / 4096, colours 5-bit channel / 31 with the alpha bit raw (A, R, G, B
 * floats into @p argb, 4 x 4). @return 0 when the mesh has no such context (the outputs are left alone)
 */
int GfxModelMeshQuad(const tInstanceRecord* instance, int mesh, float pos[4][3], float uv[4][2], float argb[4][4]);

#endif /* HOST_GFX_MODELCACHE_H */
