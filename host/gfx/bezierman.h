// Host platform layer: plat/gfx, the PC renderer's terrain patch manager (round S2; notes/port/RENDERER3D.md §3.2,
// notes/port/TERRAIN.md §3). Never compiled by the PS2 build.
//
// cBezierMan_construct (replaced) makes a cPCBezierMan, or the cNullBezierMan with SSX3_GFX=null. It queues patches
// as cNullBezierMan does (the PS2's lists, the patch hook) and owns the terrain grids: each patch's kGfxPatchGrid x
// kGfxPatchGrid grid (gfxdraw.h sGfxPatchGrid: positions, base UVs, lightmap UVs) is evaluated from its record when the
// stream resolves the patch (cPCChunkResolve, chunkresolve.h) and freed when the stream unresolves it. Grids are keyed
// by resource id; a cached grid whose record address changed is rebuilt (stale). A patch drawn without a grid gets
// one at AddPatch (late). A freed grid waits for the end of the frame (EndFrame), as the frame's records may point at
// it. SSX3_GFX_STATS adds the counts to the renderer's stats line.
//
// Welding: neighbours evaluate their shared edge from their own coefficients, so the float32 points differ in the last
// bits (or by the data's own gaps, TERRAIN.md §9), and rasterizing them leaves pin-holes. Each new grid's 28 boundary
// vertices therefore snap to a boundary vertex of a cached grid within SSX3_GFX_WELD cm (default kDefaultWeld; 0
// turns it off): the first grid's point is the shared one, held by a reference count until every grid using it is
// unresolved.
#ifndef HOST_GFX_BEZIERMAN_H
#define HOST_GFX_BEZIERMAN_H

#include "nullfactories.h"
#include "gfxdraw.h"

class cPCBezierMan : public cNullBezierMan {
public:
    /** Grid cache counts since the start (mLive and mRetired are current). */
    struct sCacheStats {
        int mBuilt;                 ///< grids evaluated at resolve
        int mLate;                  ///< grids evaluated at AddPatch (the patch had none)
        int mStale;                 ///< cached grids whose record address changed (rebuilt; counted in mLate)
        int mFreed;                 ///< grids freed (unresolve, then the end of that frame)
        int mUnknown;               ///< unresolves of a patch with no grid
        int mLive;                  ///< grids cached now
        int mPeak;                  ///< the most grids cached at once
        int mRetired;               ///< grids unresolved this frame, freed at its end
        int mWelded;                ///< boundary vertices snapped to a cached grid's (since the start)
        float mWeldMax;             ///< the largest snap distance, cm
        int mWeldPoints;            ///< shared boundary points held now
    };

    cPCBezierMan();
    virtual ~cPCBezierMan();
    virtual void Purge();

    /** The stream resolved @p patch (its light-page id already fixed): evaluates and caches its grid. */
    void PatchResolved(const tPatchRecord* patch);
    /** The stream is about to free @p patch: its grid leaves the cache and is freed at the end of the frame. */
    void PatchUnresolved(const tPatchRecord* patch);
    /** @p patch's grid (built now if it has none, or if the cached one was built from another record address). */
    const sGfxPatchGrid* Grid(const tPatchRecord* patch);
    /** The frame is drawn: frees the grids unresolved during it. */
    void EndFrame();
    const sCacheStats& CacheStats() const { return mCache; }

    /** The cPCBezierMan the factory made, or 0 (SSX3_GFX=null, or before cSSXApp::init). */
    static cPCBezierMan* Active() { return sActive; }

private:
    enum {
        kBuckets = 4096,
        kBoundary = 4 * (kGfxPatchGrid - 1),    ///< a grid's boundary vertices
        kWeldBuckets = 1 << 15
    };
    static const float kDefaultWeld;
    struct sEntry {
        sGfxPatchGrid mGrid;
        sEntry* mNext;
        int mWeld[kBoundary];       ///< the shared points its boundary vertices use (indices into mPoints), or -1
    };
    /** A shared boundary point: its position, the grids using it, its hash chain (or the free list). */
    struct sPoint {
        float mPos[3];
        int mRefs;
        int mNext;
        int mCell;                  ///< its hash bucket
    };
    static unsigned int bucketOf(unsigned int rid);
    sEntry* find(unsigned int rid) const;
    sEntry* build(const tPatchRecord* patch);
    void retire(unsigned int rid);
    int cellOf(int x, int y, int z) const;
    void weld(sEntry* e);
    void unweld(sEntry* e);

    sEntry** mBuckets;              ///< kBuckets chains (host heap: the object itself is in the game's arena)
    sEntry* mRetiredList;           ///< chained through mNext
    sEntry* mRetiredOld[3];         ///< round F1 (GfxPaceKeepFrames): the last frames' retired grids, freed after them
    sCacheStats mCache;
    float mWeldDistance;            ///< SSX3_GFX_WELD, cm (0: off)
    int* mWeldBuckets;              ///< kWeldBuckets heads of sPoint chains, -1 empty (host heap)
    sPoint* mPoints;
    int mNumPoints, mMaxPoints;
    int mFreePoint;                 ///< the free list of mPoints, -1 empty
    static cPCBezierMan* sActive;
};

/**
 * Fills @p grid from @p patch as the PS2's cBezierCache does (evalPatchPositions, fillPatchUVs,
 * fillPatchLightmapUVs; TERRAIN.md §3) at kGfxPatchGrid: s = i * step with step = 1 / 7 in float32, rows (s^3, s^2,
 * s, 1), the two sums accumulated in VU lane order.
 */
void GfxEvalPatchGrid(const tPatchRecord* patch, sGfxPatchGrid* grid);

#endif /* HOST_GFX_BEZIERMAN_H */
