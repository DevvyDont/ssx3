#ifndef MAIN_GAMERENDER_H
#define MAIN_GAMERENDER_H

// FrustumIntersector: what one camera sees. Its constructor walks the world's octree and files every instance, patch,
// fog volume and light halo as wholly in view ("inside") or on the view's edge ("crossing"); cGame's render functions
// draw from the lists. docs/classes/frustumintersector.md has the evidence.

#include "layout.h"
#include "bx/math3d.h"                  // t4Matrix
#include "eeasm.h"                      // EE_INLINE_ASM

struct cOcclusionMan;
struct tBoundBox;
struct cWorld;
struct tInstanceRecord;
struct tPatchRecord;
struct tParticleInstanceRecord;
struct tHaloRecord;
struct nash_Cell;                       // intersect/bxnash.h (On Tour nash::Cell)

// An octree cell in view.
struct CellClipT {
    const nash_Cell* pCell;                    // 0x0
    unsigned int uVisMask;                     // 0x4  the clip planes still to test, 0 for none
};

CHECK_OFFSET(CellClipT, pCell, 0x0);
CHECK_OFFSET(CellClipT, uVisMask, 0x4);
CHECK_SIZE(CellClipT, 0x8);

struct cBXNash;

// The lists' capacities (names ours). The PS2's are retail's ([O] On Tour's arrays; [P] the preview's arraysize
// asserts). Round GB1 (docs/port/LIMITS.md, RENDERER3D.md "GB1 results"): the host's are larger, for the PC's wider
// views (21:9 and 32:9 pictures, a vertical field of view up to 101 degrees) and imported tracks: each list is 4 times
// retail's (SSX 3's own tracks at the widest settings file up to 484 crossing cells of 512; the view as the band puts
// 765 patches of OG's Pipe Dream across the view's edges). FrustumIntersector is a stack object of cGame_render, never
// stored or sent, so the host lays it out its own way (HOST_OWN_LAYOUT below).
#ifdef HOST
enum {
    kFrustumMaxCells = 2048, kFrustumMaxInstancesInside = 8192, kFrustumMaxInstancesCrossing = 4096,
    kFrustumMaxPatchesInside = 8192, kFrustumMaxPatchesCrossing = 2048, kFrustumMaxFogVolumesInside = 512,
    kFrustumMaxFogVolumesCrossing = 256, kFrustumMaxLightHalosInside = 1024, kFrustumMaxLightHalosCrossing = 512
};
#else
enum {
    kFrustumMaxCells = 512, kFrustumMaxInstancesInside = 2048, kFrustumMaxInstancesCrossing = 1024,
    kFrustumMaxPatchesInside = 2048, kFrustumMaxPatchesCrossing = 512, kFrustumMaxFogVolumesInside = 128,
    kFrustumMaxFogVolumesCrossing = 64, kFrustumMaxLightHalosInside = 256, kFrustumMaxLightHalosCrossing = 128
};
#endif /* HOST */

struct FrustumIntersector {
    cOcclusionMan* occlusionman;               // 0x0000
    const tBoundBox* camerabox;                // 0x0004
    char unk_0008[0x8];                        // 0x0008
    t4Matrix VFIntersect;                      // 0x0010  the view for the test on VU0
    t4Matrix GFIntersect;                      // 0x0050
    cWorld* world;                             // 0x0090
    int numcellsinside;                        // 0x0094
    CellClipT cellsinside[kFrustumMaxCells];   // 0x0098
    int numcellscrossing;                      // 0x1098
    CellClipT cellscrossing[kFrustumMaxCells]; // 0x109C
    int numinstancesinside;                    // 0x209C
    tInstanceRecord* instancesinside[kFrustumMaxInstancesInside]; // 0x20A0
    int numinstancescrossing;                  // 0x40A0
    tInstanceRecord* instancescrossing[kFrustumMaxInstancesCrossing]; // 0x40A4
    tInstanceRecord* lastinstance;             // 0x50A4  waits for the result of its test
    int numpatchesinside;                      // 0x50A8
    tPatchRecord* patchesinside[kFrustumMaxPatchesInside]; // 0x50AC
    int numpatchescrossing;                    // 0x70AC
    tPatchRecord* patchescrossing[kFrustumMaxPatchesCrossing]; // 0x70B0
    tPatchRecord* lastpatch;                   // 0x78B0  waits for the result of its test
    int numfogvolumesinside;                   // 0x78B4
    tParticleInstanceRecord* fogvolumesinside[kFrustumMaxFogVolumesInside]; // 0x78B8
    tParticleInstanceRecord* lastfogvolume;    // 0x7AB8  waits for the result of its test
    int numfogvolumescrossing;                 // 0x7ABC
    tParticleInstanceRecord* fogvolumescrossing[kFrustumMaxFogVolumesCrossing]; // 0x7AC0
    int numlighthalosinside;                   // 0x7BC0
    tHaloRecord* lighthalosinside[kFrustumMaxLightHalosInside]; // 0x7BC4
    int numlighthaloscrossing;                 // 0x7FC4
    tHaloRecord* lighthaloscrossing[kFrustumMaxLightHalosCrossing]; // 0x7FC8
#if EE_INLINE_ASM
    char unk_81C8[0x8];                        // 0x81C8
#else
    unsigned int pendingTestResult;            // 0x81C8  the last test's result, which the PS2 keeps in a VU0 register
    char unk_81CC[0x4];
#endif /* EE_INLINE_ASM */

    // The VU0 occluder microprogram's (0xEF0) result for a bounding sphere that a masked occluder hides (name ours;
    // docs/port/VU0_MICRO.md): [U] AddAllInstancesInside, AddAllPatchesInside and AddAllTypedInside keep a node
    // unless the test gives 2.
    enum { kSphereTestOccluded = 2 };

    void AddAllInstancesCrossing(CellClipT* list, int count) __asm__("FrustumIntersector_AddAllInstancesCrossing");
    void AddAllPatchesCrossing(CellClipT* list, int count) __asm__("FrustumIntersector_AddAllPatchesCrossing");
    void AddAllTypedCrossing(CellClipT* items, int n) __asm__("FrustumIntersector_AddAllTypedCrossing");
    void AddAllInstancesInside(CellClipT* list_, int count) __asm__("FrustumIntersector_AddAllInstancesInside");
    void AddAllPatchesInside(CellClipT* list_, int count) __asm__("FrustumIntersector_AddAllPatchesInside");
    void AddAllTypedInside(CellClipT* list, int count) __asm__("FrustumIntersector_AddAllTypedInside");
    void crossingpatch(void *vnode, unsigned int frustum) __asm__("FrustumIntersector_crossingpatch");
    void crossingfogvolume(tParticleInstanceRecord* obj, unsigned int frustum)
        __asm__("FrustumIntersector_crossingfogvolume");

    // The lists, each with its length: what is wholly in view and what crosses its edge.
    tInstanceRecord* const* getinstancesinside(int& num) const { num = numinstancesinside; return instancesinside; }
    tInstanceRecord* const* getinstancescrossing(int& num) const
    {
        num = numinstancescrossing;
        return instancescrossing;
    }
    tPatchRecord* const* getpatchesinside(int& num) const { num = numpatchesinside; return patchesinside; }
    tPatchRecord* const* getpatchescrossing(int& num) const { num = numpatchescrossing; return patchescrossing; }
    tParticleInstanceRecord* const* getfogvolumesinside(int& num) const
    {
        num = numfogvolumesinside;
        return fogvolumesinside;
    }
    tParticleInstanceRecord* const* getfogvolumescrossing(int& num) const
    {
        num = numfogvolumescrossing;
        return fogvolumescrossing;
    }
    tHaloRecord* const* gethalorecordsinside(int& num) const { num = numlighthalosinside; return lighthalosinside; }
    tHaloRecord* const* gethalorecordscrossing(int& num) const
    {
        num = numlighthaloscrossing;
        return lighthaloscrossing;
    }

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    FrustumIntersector(cBXNash* nash, cOcclusionMan* occlusionMan, const tBoundBox* cameraBox, cWorld* world)
        __asm__("__18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld");
};

HOST_OWN_LAYOUT(FrustumIntersector); // runtime-only (cGame_render's stack object): the host's lists are larger
CHECK_OFFSET(FrustumIntersector, occlusionman, 0x0000);
CHECK_OFFSET(FrustumIntersector, camerabox, 0x0004);
CHECK_OFFSET(FrustumIntersector, unk_0008, 0x0008);
CHECK_OFFSET(FrustumIntersector, VFIntersect, 0x0010);
CHECK_OFFSET(FrustumIntersector, GFIntersect, 0x0050);
CHECK_OFFSET(FrustumIntersector, world, 0x0090);
CHECK_OFFSET(FrustumIntersector, numcellsinside, 0x0094);
CHECK_OFFSET(FrustumIntersector, cellsinside, 0x0098);
CHECK_OFFSET(FrustumIntersector, numcellscrossing, 0x1098);
CHECK_OFFSET(FrustumIntersector, cellscrossing, 0x109C);
CHECK_OFFSET(FrustumIntersector, numinstancesinside, 0x209C);
CHECK_OFFSET(FrustumIntersector, instancesinside, 0x20A0);
CHECK_OFFSET(FrustumIntersector, numinstancescrossing, 0x40A0);
CHECK_OFFSET(FrustumIntersector, instancescrossing, 0x40A4);
CHECK_OFFSET(FrustumIntersector, lastinstance, 0x50A4);
CHECK_OFFSET(FrustumIntersector, numpatchesinside, 0x50A8);
CHECK_OFFSET(FrustumIntersector, patchesinside, 0x50AC);
CHECK_OFFSET(FrustumIntersector, numpatchescrossing, 0x70AC);
CHECK_OFFSET(FrustumIntersector, patchescrossing, 0x70B0);
CHECK_OFFSET(FrustumIntersector, lastpatch, 0x78B0);
CHECK_OFFSET(FrustumIntersector, numfogvolumesinside, 0x78B4);
CHECK_OFFSET(FrustumIntersector, fogvolumesinside, 0x78B8);
CHECK_OFFSET(FrustumIntersector, lastfogvolume, 0x7AB8);
CHECK_OFFSET(FrustumIntersector, numfogvolumescrossing, 0x7ABC);
CHECK_OFFSET(FrustumIntersector, fogvolumescrossing, 0x7AC0);
CHECK_OFFSET(FrustumIntersector, numlighthalosinside, 0x7BC0);
CHECK_OFFSET(FrustumIntersector, lighthalosinside, 0x7BC4);
CHECK_OFFSET(FrustumIntersector, numlighthaloscrossing, 0x7FC4);
CHECK_OFFSET(FrustumIntersector, lighthaloscrossing, 0x7FC8);
#if EE_INLINE_ASM
CHECK_OFFSET(FrustumIntersector, unk_81C8, 0x81C8);
#else
CHECK_OFFSET(FrustumIntersector, pendingTestResult, 0x81C8);
#endif /* EE_INLINE_ASM */
CHECK_SIZE(FrustumIntersector, 0x81D0);

// Visits the octree for the constructor: files a cell in view and goes on with its children.
struct FrustumCallback {
    FrustumIntersector* intersector;           // 0x0  where the cells go
    cOcclusionMan* occlusionman;               // 0x4
    unsigned int vismask_;                     // 0x8  the occluders still to test
    int insidefrustum_;                        // 0xC  the parent was wholly in view: no need to test

    static t4Vector cellBoxExtents[2] __asm__("FrustumCallback_cellBoxExtents");
};

CHECK_OFFSET(FrustumCallback, intersector, 0x0);
CHECK_OFFSET(FrustumCallback, occlusionman, 0x4);
CHECK_OFFSET(FrustumCallback, vismask_, 0x8);
CHECK_OFFSET(FrustumCallback, insidefrustum_, 0xC);
CHECK_SIZE(FrustumCallback, 0x10);

#ifdef HOST
/**
 * The host's bound on FrustumIntersector's lists (round GB1, docs/port/RENDERER3D.md "GB1 results"). Retail appends
 * to every list with no capacity check (the July 2003 preview asserted "numpatchescrossing < arraysize(...)"), so a
 * view with more objects than a list holds writes over the members after it: an imported track's 553 patches
 * crossing the view ran over patchescrossing[512] into the fog volumes (round T7B). On the host each append first asks
 * FrustumListRoom: a full list files nothing more for that view (the object is not drawn), and
 * host/gfx/frustumlists.cpp logs it once per list. It never triggers unless the list would overflow.
 */
enum FrustumListId {
    kFrustumCellsInside, kFrustumCellsCrossing, kFrustumInstancesInside, kFrustumInstancesCrossing,
    kFrustumPatchesInside, kFrustumPatchesCrossing, kFrustumFogVolumesInside, kFrustumFogVolumesCrossing,
    kFrustumLightHalosInside, kFrustumLightHalosCrossing, kFrustumListCount
};

/** A list's capacity in entries (the array member @p array). */
#define FRUSTUM_CAPACITY(array) ((int)(sizeof(array) / sizeof((array)[0])))

/** Logs the full list @p list once and counts the object it drops (host/gfx/frustumlists.cpp); returns 0. */
extern "C" int GfxFrustumListFull(int list, int capacity);

/**
 * Whether list @p list, holding @p count of its @p capacity entries, takes one more.
 * @return nonzero while there is room; 0 for a full list (GfxFrustumListFull logs it)
 */
static inline int FrustumListRoom(int list, int count, int capacity)
{
    return count < capacity || GfxFrustumListFull(list, capacity);
}

/** FrustumListRoom for the array member @p array (its capacity) holding @p count entries. */
#define FRUSTUM_LIST_ROOM(list, array, count) FrustumListRoom((list), (count), FRUSTUM_CAPACITY(array))

/** The end of one view's query: the test switch SSX3_FRUSTUM_STATS logs the lists' peaks (frustumlists.cpp). */
extern "C" void GfxFrustumListsDone(const FrustumIntersector* intersector);
#endif /* HOST */

extern "C" void FrustumCallback_operatorCall(void* vctx, void* vnode, void* vcfg);

#endif /* MAIN_GAMERENDER_H */
