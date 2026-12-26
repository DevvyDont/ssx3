// Host platform layer: plat/gfx, the null twins of the other renderer factories (see nullfactories.h).
// Never compiled by the PS2 build.
#include "nullfactories.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#pragma clang diagnostic pop

#include "../plat/arena.h"         // PlatHostObjectAlloc (round N0E)

// ---- cBezierMan -------------------------------------------------------------------------------------------------

// cBezierMan_construct (the factory) is in bezierman.cpp: it makes cPCBezierMan, or this class with SSX3_GFX=null.

static tGfxPatchHook sPatchHook;
static void* sPatchHookCtx;

void GfxSetPatchHook(tGfxPatchHook hook, void* ctx)
{
    sPatchHook = hook;
    sPatchHookCtx = ctx;
}

static tGfxPatchDrawHook sPatchDrawHook;
static void* sPatchDrawHookCtx;

void GfxSetPatchDrawHook(tGfxPatchDrawHook hook, void* ctx)
{
    sPatchDrawHook = hook;
    sPatchDrawHookCtx = ctx;
}

cNullBezierMan::cNullBezierMan()
    : mNearLOD(3000.0f), mFarLOD(15000.0f), mLmapStart(0), mWireMode(1), mLightMaps(1), mShadows(1)
{
    mNumQueued[0] = mNumQueued[1] = mNumQueued[2] = mNumQueued[3] = 0;
}

cNullBezierMan::~cNullBezierMan()
{
}

/** Init (PS2: the patch cache, three VIF packet caches, the UV grids): the PS2's switches and LOD distances. */
void cNullBezierMan::Init()
{
    GFX_SLOT("cBezierMan::Init", " ");
    mWireMode = mLightMaps = mShadows = 1;
    mLmapStart = 0;
    mNearLOD = 3000.0f;
    mFarLOD = 15000.0f;
}

void cNullBezierMan::Purge()
{
    GFX_SLOT("cBezierMan::Purge", " ");
}

void cNullBezierMan::SetNearLOD(float nearLOD)
{
    GFX_SLOT("cBezierMan::SetNearLOD", "%g", nearLOD);
    mNearLOD = nearLOD;
}

void cNullBezierMan::SetFarLOD(float farLOD)
{
    GFX_SLOT("cBezierMan::SetFarLOD", "%g", farLOD);
    mFarLOD = farLOD;
}

float cNullBezierMan::GetNearLOD()
{
    GFX_SLOT("cBezierMan::GetNearLOD", " ");
    return mNearLOD;
}

float cNullBezierMan::GetFarLOD()
{
    GFX_SLOT("cBezierMan::GetFarLOD", " ");
    return mFarLOD;
}

void cNullBezierMan::SetLmapStart(int lmapStart)
{
    GFX_SLOT("cBezierMan::SetLmapStart", "%d", lmapStart);
    mLmapStart = lmapStart;
}

void cNullBezierMan::EnableWireMode(bool enable)
{
    GFX_SLOT("cBezierMan::EnableWireMode", "%d", enable);
    mWireMode = enable;
}

void cNullBezierMan::EnableLightMaps(bool enable)
{
    GFX_SLOT("cBezierMan::EnableLightMaps", "%d", enable);
    mLightMaps = enable;
}

void cNullBezierMan::EnableShadows(bool enable)
{
    GFX_SLOT("cBezierMan::EnableShadows", "%d", enable);
    mShadows = enable;
}

int cNullBezierMan::IsWireModeEnabled()
{
    GFX_SLOT("cBezierMan::IsWireModeEnabled", " ");
    return mWireMode;
}

int cNullBezierMan::IsLightMapsEnabled()
{
    GFX_SLOT("cBezierMan::IsLightMapsEnabled", " ");
    return mLightMaps;
}

int cNullBezierMan::IsShadowsEnabled()
{
    GFX_SLOT("cBezierMan::IsShadowsEnabled", " ");
    return mShadows;
}

/** ClearPatches: the queues start again (the PS2 empties its four patch lists). */
void cNullBezierMan::ClearPatches()
{
    GFX_SLOT("cBezierMan::ClearPatches", " ");
    mNumQueued[0] = mNumQueued[1] = mNumQueued[2] = mNumQueued[3] = 0;
}

/** DrawPatches: the patches were reported at AddPatch; the DrawPatches hook (round G1) adds the snow sparkles. */
void cNullBezierMan::DrawPatches()
{
    GFX_SLOT("cBezierMan::DrawPatches", " ");
    if (sPatchDrawHook)
        sPatchDrawHook(sPatchDrawHookCtx);
}

extern int cRenderToggles_m_DisablePatches;

/** The 4-argument AddPatch (cPS2BezierMan's): the 5-argument one, unless the patch render toggle is set. */
void cNullBezierMan::AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip)
{
    GFX_SLOT("cBezierMan::AddPatch", "%p, %d", (void*)patch, clip);
    if (cRenderToggles_m_DisablePatches == 0)
        AddPatch(patch, edgeLods, textureIds, clip, 0);
}

extern "C" int PcTracksPatchPool(void);    // pc/tracks/sky.cpp

/**
 * The 5-argument AddPatch (cPS2BezierMan's queues): four equal edge sizes go to that uniform list (4 x 4: 900,
 * 6 x 6: 220, 8 x 8: 50), anything else to the mixed list (75); a full list drops the patch. Each patch goes to the
 * patch hook with its list (-1: dropped). An imported track whose source game draws a view's patches from one pool
 * (PcTracksPatchPool: SSX 2000's 2048 records, docs/tracks/OG.md 20.9) drops a patch only once the view's four lists
 * hold the pool together.
 */
void cNullBezierMan::AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip,
                              tLightMats* lightMats)
{
    GFX_SLOT("cBezierMan::AddPatch(lit)", "%p, %d, %p", (void*)patch, clip, (void*)lightMats);
    static const int kCaps[4] = {900, 220, 50, 75};
    int list;
    if (edgeLods[0] == edgeLods[2] && edgeLods[1] == edgeLods[3] && edgeLods[0] == edgeLods[1]) {
        switch (edgeLods[0]) {
        case 4:
            list = 0;
            break;
        case 6:
            list = 1;
            break;
        case 8:
            list = 2;
            break;
        default:
            return;                 // the PS2 queues no other size
        }
    } else {
        list = 3;
    }
    int pool = PcTracksPatchPool();
    if (pool > 0 ? mNumQueued[0] + mNumQueued[1] + mNumQueued[2] + mNumQueued[3] < pool
                 : mNumQueued[list] < kCaps[list])
        mNumQueued[list]++;
    else
        list = -1;
    if (sPatchHook)
        sPatchHook(sPatchHookCtx, patch, edgeLods, textureIds, clip, list);
}

// ---- cLensFxMan -------------------------------------------------------------------------------------------------

/**
 * cLensFxMan_construct (replaced: _Z20cLensFxMan_constructv): on the PS2 a cPS2LensFxMan tagged "LensFX" (cGame::load,
 * 0x6820 bytes). Here in the host heap with a stand-in of that size in the game's (round N0E: PlatHostObjectAlloc).
 */
cLensFxMan* cLensFxMan_construct()
{
    void* mem = PlatHostObjectAlloc(sizeof(cNullLensFxMan), 0x6820, "LensFX", 0);
    return new (mem) cNullLensFxMan;
}

static tGfxZSampleHook sZSampleHook;
static void* sZSampleHookCtx;

void GfxSetZSampleHook(tGfxZSampleHook hook, void* ctx)
{
    sZSampleHook = hook;
    sZSampleHookCtx = ctx;
}

/**
 * sampleZBuffer (PS2: the halo's depth samples read back from the GS): the PC renderer's depth test when it has one
 * (GfxSetZSampleHook), else fully visible and 1 like the PS2's. A light halo's answer goes into its world record
 * (cLensFxMan::SampleLens: m_fOcclude), presentation state in game memory: noted for online rollback (PlatPresNote).
 */
int cNullLensFxMan::sampleZBuffer(cHalo* halo, float* visibility)
{
    GFX_SLOT("cLensFxMan::sampleZBuffer", "%p", (void*)halo);
    if (halo->mpHalo)
        PlatPresNote(halo->mpHalo->m_fOcclude, (int)sizeof halo->mpHalo->m_fOcclude);
    if (sZSampleHook)
        return sZSampleHook(sZSampleHookCtx, halo, visibility);
    *visibility = 1.0f;
    return 1;
}

// ---- cFogParticleMan --------------------------------------------------------------------------------------------

/**
 * cFogParticleMan_construct (gameload.cpp's host branch): on the PS2 cGame::load allocates a cPS2FogParticleMan (0x3010
 * bytes, "cPS2FogParticleMan"). Here the null one in the host heap, with a stand-in of that size in the game's (round
 * N0E: PlatHostObjectAlloc).
 */
cFogParticleMan* cFogParticleMan_construct()
{
    void* mem = PlatHostObjectAlloc(sizeof(cNullFogParticleMan), 0x3010, "cPS2FogParticleMan", 0);
    return new (mem) cNullFogParticleMan;
}

static tGfxFogAddHook sFogAdd;
static tGfxFogRenderHook sFogRender;
static void* sFogCtx;

void GfxSetFogHooks(tGfxFogAddHook add, tGfxFogRenderHook render, void* ctx)
{
    sFogAdd = add;
    sFogRender = render;
    sFogCtx = ctx;
}

void cNullFogParticleMan::addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip)
{
    GFX_SLOT("cFogParticleMan::addFogInstance", "%p, %d, %d", instances, count, clip);
    if (sFogAdd)
        sFogAdd(sFogCtx, this, (void*)instances, count, clip);
}

void cNullFogParticleMan::platformrender()
{
    GFX_SLOT("cFogParticleMan::platformrender", " ");
    if (sFogRender)
        sFogRender(sFogCtx, this);
}
