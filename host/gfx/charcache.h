// Host platform layer: plat/gfx, the PC renderer's character cache (round S4; notes/port/RENDERER3D.md §3.3,
// notes/port/MODELS.md §7, notes/port/VU1.md §6). Never compiled by the PS2 build.
//
// Characters are not streamed: a cAnimModel unpacks each MPF part (a tMdfModelHeader with its data behind it) and
// hands it to cGraphicsMan::ResolveCharModel (slot 109), which relocates it (cPS2GraphicsMan_ResolveCharModel: the
// chunk, sub-mesh and key pointers, the texture ids, the shared blended-matrix ids of each matrix list). Right after
// that the renderer converts the part once:
//   - every chunk (one texture) with flag 1 or 0x100: each sub-mesh's chain (a CALL of its first key: CNT blocks up to
//     RET, carrying its own MSCALs; morph chunks: one batch per key) decoded batch by batch (MODELS.md §7: the header
//     V4-32, then STCYCL 3,1 with V4-16 (u, v, boneAddr, nrmAddr), V3-16 normal, V3-32 position);
//   - per vertex its bind-pose position, normal (1.15), UV (4.12) and its palette entry: matrix slot k = (boneAddr -
//     0x11) / 4 (MSCAL 0x0: per vertex; 0x50: the batch header's) of the sub-mesh's matrix list, i.e. the shared
//     blended-matrix id the list names (GenerateBlendedMatrices' output index);
//   - the GIF strips cut into triangle lists (alternate winding, zero-area triangles dropped, as model_convert.py);
//   - the environment pass (MSCAL 0x30: VU1 §6, the main pass's output packet re-textured on context 2) marks the
//     batch the VU would re-use: the last one drawn in that TOPS buffer (the VIF flips TOPS at every MSCAL), so the
//     chunk gets a second index list of those batches' triangles;
//   - shadow batches (MSCAL 0x20, chain 6's 0xCB8: the _Shdw parts, which DrawCharShadowModel draws) carry the header
//     and then V4-32 x n at qw (2 + strips): x, y, z and the vertex's boneAddr as an integer in w (no UV or normal);
//     their triangles are the chunk's third index list (round S7).
// Morph chunks (flag 0x100: the faces, the hands' finger poses, the board flex) keep, per key, its batch's vertex range
// and its targets' delta blocks (sGfxCharMorphKey); GfxCharMorph adds the weighted deltas per draw (round Q1: the PS2
// draws them: blinks, lip-sync, fists and peace signs; the base shape alone is a neutral face and flat open hands).
// The cache is keyed by the header's address; PurgeCharModel (cAnimModel's destructor) / PurgeCharModels
// (cGame::purge) retire entries, freed at the end of the frame (the frame's records point into them). A draw whose
// header no longer matches its entry (the memory reused) converts it again ("stale").
#ifndef HOST_GFX_CHARCACHE_H
#define HOST_GFX_CHARCACHE_H

struct tMdfModelHeader;

/** A character vertex in bind pose (model space), as chain 6 reads it. */
struct sGfxCharVertex {
    float mX, mY, mZ;           ///< V3-32 position
    float mNx, mNy, mNz;        ///< itof15 of the V3-16 normal
    float mU, mV;               ///< itof12 of the V4-16 texture coordinates
    unsigned short mBone;       ///< the palette (blended-matrix) entry of its position matrix
    unsigned short mNormalBone; ///< the palette entry of its normal rows (nrmAddr; the same matrix on this disc)
};

/** One chunk of a converted part: one texture, its triangles, the environment pass's subset and its shadow mesh. */
struct sGfxCharChunk {
    unsigned int mFlags;        ///< the chunk flags (1: draw, 0x100: morph, 0x10: shadow, 0x8000: alpha-blended)
    int mFirstVertex, mNumVertices;     ///< into sGfxCharMesh::mVertices
    int mFirstIndex, mNumIndices;       ///< into mIndices, relative to mFirstVertex: every drawn batch
    int mFirstEnvIndex, mNumEnvIndices; ///< the batches the environment pass re-draws (same vertices)
    int mFirstShadowIndex, mNumShadowIndices;   ///< the shadow batches (MSCAL 0x20; their vertices: no UV, normal)
};

/**
 * One key of a morph chunk (flag 0x100): its batch's vertices and its morph targets' delta blocks, as DrawCharModel
 * sends them after the batch (MODELS.md §7).
 */
struct sGfxCharMorphKey {
    int mFirstVertex, mNumVertices;     ///< the batch's vertices in sGfxCharMesh::mVertices
    const unsigned char* mDeltas;       ///< target 0's block (a RET tag; target j + 1's follows at + (qwc + 1) qw)
};

/** A converted MPF part. */
struct sGfxCharMesh {
    const tMdfModelHeader* mHeader;
    const char* mData;
    char mName[16];             ///< the header's name when converted (the staleness check)
    int mNumChunks;
    sGfxCharChunk* mChunks;
    sGfxCharVertex* mVertices;
    int mNumVertices;
    unsigned short* mIndices;   ///< every chunk's lists: draw, environment, then shadow
    int mNumIndices;
    int mBatches, mEnvBatches, mShadowBatches, mMorphBatches;
    int mBadBatches;            ///< batches whose arrays did not add up, or whose matrix slot is outside its list
    int mBadChains;             ///< chains with an unknown DMA tag or VIF code
    int mMaxPalette;            ///< 1 + the largest palette entry a vertex uses
    sGfxCharMorphKey* mMorphKeys;       ///< every morph chunk's keys (round Q1)
    int mNumMorphKeys;
};

class cPCCharCache {
public:
    struct sStats {
        int mBuilt, mLate, mStale, mFreed, mUnknown, mLive, mPeak, mRetired;
        int mLiveVertices;
    };

    static cPCCharCache& Get();

    /** cGraphicsMan::ResolveCharModel relocated @p header (data at @p data): converts it (replacing any entry). */
    void Resolved(const tMdfModelHeader* header, const char* data);
    /** The part is being purged: its mesh is freed at the end of the frame. */
    void Purged(const tMdfModelHeader* header);
    /** Every part (cGame::purge): all entries retire. */
    void PurgedAll();
    /** @p header's mesh, converted now when there is none or the entry is stale (0 when the part has no data). */
    const sGfxCharMesh* Mesh(const tMdfModelHeader* header, const char* data);
    /** The frame is drawn: frees the retired entries. */
    void EndFrame();
    const sStats& Stats() const { return mStats; }

private:
    enum { kBuckets = 512 };
    struct sEntry {
        sGfxCharMesh mMesh;
        sEntry* mNext;
    };
    cPCCharCache();
    static unsigned int bucketOf(const void* key);
    sEntry* find(const void* header) const;
    sEntry* build(const tMdfModelHeader* header, const char* data);
    void retire(sEntry* e);

    sEntry* mEntries[kBuckets];
    sEntry* mRetired;
    sEntry* mRetiredOld[3];         ///< round F1 (GfxPaceKeepFrames): the last frames' retired meshes, freed after them
    sStats mStats;
};

/**
 * Converts the part @p header / @p data into @p mesh (host heap; GfxCharMeshFree releases it). The cache's converter;
 * SSX3_CHAR_LOG=path logs each conversion's counts. @return 0 when nothing could be decoded
 */
int GfxCharMeshBuild(const tMdfModelHeader* header, const char* data, sGfxCharMesh* mesh);
/** Frees what GfxCharMeshBuild allocated for @p mesh and clears it. */
void GfxCharMeshFree(sGfxCharMesh* mesh);
/**
 * Round Q1: DrawCharModel's morph path (chunk flag 0x100) on the CPU. The part's weights are @p header's run-time
 * pointer at 0x40 (cAnimModel's morph channels, which the animation blend writes every frame) for its 0x50 targets.
 * As DrawCharModel sends them: nothing unless a weight exceeds 0.01; then target 0 at its weight (0 if negative) and
 * each other target whose weight exceeds 0.01. Each target's records move one vertex of the key's batch each (the
 * VU1 morph program, VU1.md §6): position += itof15(delta) x weight x 12800, in bind pose, before skinning.
 * SSX3_CHAR_MORPH=0 draws the base shapes (the state before round Q1).
 * @return the part's bind-pose positions with the deltas added (3 floats per vertex of @p mesh, in the frame arena),
 *         or 0 when no target is on (draw the base shape)
 */
const float* GfxCharMorph(const sGfxCharMesh* mesh, const tMdfModelHeader* header);

/**
 * @p bytes (rounded up to 16) of the frame arena: the frame's skinned character vertices and lit colours, valid until
 * the frame is drawn (GfxFrameArenaReset; the records point into it). @return 0 on no memory
 */
void* GfxFrameAlloc(int bytes);
/** The frame is drawn: the arena's blocks are reused from their start. */
void GfxFrameArenaReset();
/**
 * Online rollback (round N0A3): empties the current frame's arena without turning it (a re-simulated tick's dropped
 * frame: the kept ticks' arenas stay as they are).
 */
void GfxFrameArenaDiscard();
/**
 * SSX3_GFX_CHARS=0: characters off for bisecting: ResolveCharModel stays the base no-op (no relocation, no blend
 * tables: the game state before round S4) and DrawCharModel draws nothing. @return 1 unless switched off
 */
int GfxCharsEnabled();
/** A monotonic clock in milliseconds (timespec_get), for the characters' CPU time in SSX3_GFX_STATS. */
double GfxNowMs();

/**
 * SSX3_BLEND_DUMP=path (SSX3_BLEND_DUMP_SKIP=k: after k calls): appends GenerateBlendedMatrices calls to a binary
 * file for the palette check (tools: the VU0 emulation): per call n, the bone count, the bones @p mats (64 bytes
 * each), the @p table entries' links (count, then weight, index), the @p out matrices. Stops after 256 calls.
 */
void GfxBlendDump(const void* mats, const void* table, int n, const void* out);

#endif /* HOST_GFX_CHARCACHE_H */
