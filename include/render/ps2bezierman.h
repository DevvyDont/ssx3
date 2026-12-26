#ifndef RENDER_PS2BEZIERMAN_H
#define RENDER_PS2BEZIERMAN_H
#pragma interface

// cPS2BezierMan, the PS2's drawing of the terrain, which is made of Bezier patches. AddPatch queues what is in view, by
// how fine a grid each patch gets; DrawPatches turns the patches into packets for VU1 and submits them. A patch next to
// a coarser one has the coarser one's points along that edge, so that no gap shows ("mixed").
//
// Where the names come from, member by member: docs/classes/bezierman.md.

#include "layout.h"
#include "vtable.h"
#include "render/bezierman.h"
#include "render/beziercache.h"
#include "render/bxps2deferman.h"      // cTexKey

// How finely a patch is drawn: the points along an edge, and that grid's index.
enum ePatchGrid { kPatchGrid_4x4 = 4, kPatchGrid_6x6 = 6, kPatchGrid_8x8 = 8 };
enum ePatchLod { kPatchLod_4x4 = 0, kPatchLod_6x6 = 1, kPatchLod_8x8 = 2 };

struct tPatchRecord;

// A queued patch.
struct tBezierPatchEntry {
    tPatchRecord* mpPatch;          // 0x0
    int mClip;                      // 0x4  1: it crosses the edge of the view
    int mLod;                       // 0x8  ePatchLod
    short mCacheRecord;             // 0xC  its place in the cache of worked-out patches
    char unk_0E[0x2];               // 0xE
};

CHECK_OFFSET(tBezierPatchEntry, mpPatch, 0x0);
CHECK_OFFSET(tBezierPatchEntry, mClip, 0x4);
CHECK_OFFSET(tBezierPatchEntry, mLod, 0x8);
CHECK_OFFSET(tBezierPatchEntry, mCacheRecord, 0xC);
CHECK_SIZE(tBezierPatchEntry, 0x10);

struct tBezierMixedPatchEntry : tBezierPatchEntry {
    unsigned char mEdgeLods[4];     // 0x10  ePatchGrid each
};

CHECK_OFFSET(tBezierMixedPatchEntry, mpPatch, 0x00);
CHECK_OFFSET(tBezierMixedPatchEntry, mEdgeLods, 0x10);
CHECK_SIZE(tBezierMixedPatchEntry, 0x14);

// A patch that needs no pass but the first, to be drawn with others of the same textures.
struct tBezierDeferredPatch {
    cTexKey mTextures;              // 0x0
    int mLod;                       // 0x4  ePatchLod
    unsigned int mVifAddr;          // 0x8  its packet in the cache
    tBezierPatchEntry* mpEntry;     // 0xC
};

CHECK_OFFSET(tBezierDeferredPatch, mTextures, 0x0);
CHECK_OFFSET(tBezierDeferredPatch, mLod, 0x4);
CHECK_OFFSET(tBezierDeferredPatch, mVifAddr, 0x8);
CHECK_OFFSET(tBezierDeferredPatch, mpEntry, 0xC);
CHECK_SIZE(tBezierDeferredPatch, 0x10);

struct cPS2BezierMan : cBezierMan {
    enum { kMax4x4Patches = 900, kMax6x6Patches = 220, kMax8x8Patches = 50, kMaxMixedPatches = 75 };
    enum { kVifCacheBytes = 0x100 };    // a patch's packet
    // cBezierMan and the vtable pointer: 0x0000 to 0x0007
    char unk_0008[0x8];                      // 0x0008
    cBezierCache mPatchCache;                // 0x0010  the patches as grids of vertices
    char unk_0330[0xC];                      // 0x0330
    float mNearLODcm;                        // 0x033C  the distances between which the grids get coarser
    float mFarLODcm;                         // 0x0340
    int mWireModeEnabled;                    // 0x0344
    int mBasePassEnabled;                    // 0x0348
    int mLightMapsEnabled;                   // 0x034C
    int mShadowsEnabled;                     // 0x0350
    int mLmapStart;                          // 0x0354  the first light map's texture
    float unk_0358;                          // 0x0358
    char unk_035C[0x4];                      // 0x035C
    t4Matrix mShineMatrix;                   // 0x0360  for the shine's texture coordinates: it moves with the camera
    char unk_03A0[0x40];                     // 0x03A0
    t4Matrix mSparkleMatrix;                 // 0x03E0  turns with the camera, so that other flakes catch the light
    t4Vector mSparkleColour;                 // 0x0420
    float mSparkleSize;                      // 0x0430
    float mSparkleMinSize;                   // 0x0434
    float mSparkleMaxSize;                   // 0x0438
    int mSparkleCount;                       // 0x043C
    char* mVifCache[3];                      // 0x0440  by ePatchLod: the uniform patches' packets
    char* mVifCachePos[3];                   // 0x044C
    int mNum4x4Patches;                      // 0x0458  this frame's patches, by grid
    tBezierPatchEntry m4x4Patches[kMax4x4Patches]; // 0x045C
    int mNum6x6Patches;                      // 0x3C9C
    tBezierPatchEntry m6x6Patches[kMax6x6Patches]; // 0x3CA0
    int mNum8x8Patches;                      // 0x4A60
    tBezierPatchEntry m8x8Patches[kMax8x8Patches]; // 0x4A64
    int mNumMixedPatches;                    // 0x4D84  and those whose edges differ
    tBezierMixedPatchEntry mMixedPatches[kMaxMixedPatches]; // 0x4D88
    int mNumDeferredPatches;                 // 0x5364  those drawn with one pass, in runs of the same textures
    tBezierDeferredPatch mDeferredPatches[kMax4x4Patches + kMax6x6Patches + kMax8x8Patches]; // 0x5368
    char unk_9C88[0x8];                      // 0x9C88

    cPS2BezierMan() __asm__("cPS2BezierMan_cPS2BezierMan__FPv");

    virtual ~cPS2BezierMan();
    virtual void Init();
    virtual void Purge();
    virtual void Reset();
    virtual void SetNearLOD(float nearLOD);
    virtual void SetFarLOD(float farLOD);
    virtual float GetNearLOD();
    virtual float GetFarLOD();
    virtual void SetLmapStart(int lmapStart);
    virtual void EnableWireMode(bool enable);
    virtual void EnableLightMaps(bool enable);
    virtual void EnableShadows(bool enable);
    virtual int IsWireModeEnabled();
    virtual int IsLightMapsEnabled();
    virtual int IsShadowsEnabled();
    virtual void ClearPatches();
    virtual void DrawPatches();
    // The first is the second, unless patches are switched off.
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip);
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip,
                          tLightMats* lightMats);

    int GetVifCache(int shift, int idx);
    t4vect* GetBezST();
    t4vect* GetBezdST();
    void renderPatches();
    void buildVifCachePacket(int type, int idx);
    unsigned int testProjectiveTextureHits(const tPatchRecord* patch);
    void addProjectorPasses(int kind, const ulong* programs, const tBezierPatchEntry* entry, int mask,
                            ulong** packets);
    void addShinePass(sBezierCacheRecord* cached, tPatchRecord* patch, int type, const ulong* programs,
                      tBezierPatchEntry* entry, ulong** packets);
    void emitUniformPatch(int kind, int record, tBezierPatchEntry* entry, ulong** packets);
    void emitMixedPatch(int record, tBezierMixedPatchEntry* entry, const unsigned char* edgeLods, ulong** packets);
    void addSnowSparklePass(const tPatchRecord* patch, const tBezierPatchEntry* entry, ulong** packets);
    void drawSnowSparkles(ulong** packets);
    void invokeClearPatches();
};

CHECK_OFFSET(cPS2BezierMan, unk_0008, 0x0008);
CHECK_OFFSET(cPS2BezierMan, mPatchCache, 0x0010);
CHECK_OFFSET(cPS2BezierMan, unk_0330, 0x0330);
CHECK_OFFSET(cPS2BezierMan, mNearLODcm, 0x033C);
CHECK_OFFSET(cPS2BezierMan, mFarLODcm, 0x0340);
CHECK_OFFSET(cPS2BezierMan, mWireModeEnabled, 0x0344);
CHECK_OFFSET(cPS2BezierMan, mBasePassEnabled, 0x0348);
CHECK_OFFSET(cPS2BezierMan, mLightMapsEnabled, 0x034C);
CHECK_OFFSET(cPS2BezierMan, mShadowsEnabled, 0x0350);
CHECK_OFFSET(cPS2BezierMan, mLmapStart, 0x0354);
CHECK_OFFSET(cPS2BezierMan, unk_0358, 0x0358);
CHECK_OFFSET(cPS2BezierMan, unk_035C, 0x035C);
CHECK_OFFSET(cPS2BezierMan, mShineMatrix, 0x0360);
CHECK_OFFSET(cPS2BezierMan, unk_03A0, 0x03A0);
CHECK_OFFSET(cPS2BezierMan, mSparkleMatrix, 0x03E0);
CHECK_OFFSET(cPS2BezierMan, mSparkleColour, 0x0420);
CHECK_OFFSET(cPS2BezierMan, mSparkleSize, 0x0430);
CHECK_OFFSET(cPS2BezierMan, mSparkleMinSize, 0x0434);
CHECK_OFFSET(cPS2BezierMan, mSparkleMaxSize, 0x0438);
CHECK_OFFSET(cPS2BezierMan, mSparkleCount, 0x043C);
CHECK_OFFSET(cPS2BezierMan, mVifCache, 0x0440);
CHECK_OFFSET(cPS2BezierMan, mVifCachePos, 0x044C);
CHECK_OFFSET(cPS2BezierMan, mNum4x4Patches, 0x0458);
CHECK_OFFSET(cPS2BezierMan, m4x4Patches, 0x045C);
CHECK_OFFSET(cPS2BezierMan, mNum6x6Patches, 0x3C9C);
CHECK_OFFSET(cPS2BezierMan, m6x6Patches, 0x3CA0);
CHECK_OFFSET(cPS2BezierMan, mNum8x8Patches, 0x4A60);
CHECK_OFFSET(cPS2BezierMan, m8x8Patches, 0x4A64);
CHECK_OFFSET(cPS2BezierMan, mNumMixedPatches, 0x4D84);
CHECK_OFFSET(cPS2BezierMan, mMixedPatches, 0x4D88);
CHECK_OFFSET(cPS2BezierMan, mNumDeferredPatches, 0x5364);
CHECK_OFFSET(cPS2BezierMan, mDeferredPatches, 0x5368);
CHECK_OFFSET(cPS2BezierMan, unk_9C88, 0x9C88);
CHECK_SIZE(cPS2BezierMan, 0x9C90);
RETAIL_VTABLE_ALIAS("_vt$13cPS2BezierMan", "cPS2BezierMan_vtbl")

extern void* cPS2BezierMan_vtbl[16];

// The VU1 programs that draw a patch, for each grid and for the mixed ones: where each starts. The same pass for a
// patch that crosses the edge of the view is the next one.
enum { kProgram_Patch = 2, kProgram_Projector = 6, kProgram_Shine = 8 };
extern ulong* cPS2BezierMan_patchPrograms[3];
extern ulong cPS2BezierMan_mixedPatchProgramTable[12];

struct tUV {
    float u, v;
};

// What the shine's texture is looked up with before the camera turns it, and the grids' parameters behind it.
struct tPatchConstants {
    t4Matrix mMatrix;                // 0x000
    tUV mUV6x6[8][6];                // 0x040
    tUV mUV8x8[8][8];                // 0x1C0
};
extern tPatchConstants cPS2BezierMan_shineBaseMatrix;

void func_0038D660(void* self);

#endif /* RENDER_PS2BEZIERMAN_H */
