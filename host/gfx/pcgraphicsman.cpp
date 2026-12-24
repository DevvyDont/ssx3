// Host platform layer: plat/gfx, the PC renderer's front end (see pcgraphicsman.h).

#include <string.h>

#include "swbackend.h"
#include "d3d11backend.h"
#include "framepace.h"
#include "texdecode.h"
#include "texpack.h"
#include "prompts.h"
#include "uipass.h"
#include "versionlabel.h"
#include "../plat/hostlog.h"
#include "../plat/perf.h"

#include <stdio.h>

#include "pcgraphicsman.h"
#include "nullfactories.h"
#include "bezierman.h"
#include "modelcache.h"
#include "charcache.h"
#include "framedump.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "render/font.h"
#include "world/instancerecord.h"
#include "world/worldrecords.h"
#include "world/patchrecord.h"
#include "render/irradiance.h"
#include "bx/appman.h"
#include "bx/execman.h"
#pragma clang diagnostic pop

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
#include "../plat/arena.h"         // PlatHostObjectAlloc (round N0E)
extern int cRenderToggles_m_DisableMeshes;
extern int cRenderToggles_m_DisablePlayerStrips;
extern int cRenderToggles_m_DisableCharacterSpecular;
extern "C" cIrradiance* getRealTimeLights(tInstanceRecord* litObject);
extern "C" const tMaterialBlockRecord* PcTracksMovieMaterial(const tInstanceRecord* inst,
                                                             const tMaterialBlockRecord* material);
extern "C" const sGfxModelMesh* PcTracksFlagMesh(const tInstanceRecord* inst, const sGfxModelMesh* mesh,
                                                 t4Matrix* object, const unsigned char** rgba);
extern "C" const tMaterialBlockRecord* PcTracksCrowdMaterial(const tInstanceRecord* inst,
                                                             const tMaterialBlockRecord* material);
extern "C" int PcTracksTranslucentState(int* aref, int* keep);
extern "C" float PcNetFormatGhostAlpha(const float cam[3]);     // round OM1b: a Jam's ghosts (pc/net/format.cpp)
extern "C" int PcTracksPickupHidden(const tInstanceRecord* inst); // round OM1b: a Jam's own pickups (pc/tracks)

/** Round OM1b: the opacity of the character part DrawCharModel is drawing (1: solid; below: a Jam's ghost). */
static float sCharGhost = 1.0f;

/**
 * Round T5F13: 1 while RenderModel files an imported track's sorted translucent context in Tricky's state
 * (PcTracksTranslucentState): addMeshRecord drops the pixels that fail the alpha test (AFAIL KEEP; SSX 3: FB_ONLY).
 */
static int sTrackAFailKeep;

extern sDrawState gPcDefaultDrawState __asm__("sDrawState_s_defaultDrawState");   // cGraphicsMan's ctor builds it

// ---- the factory ------------------------------------------------------------------------------------------------

/**
 * cGraphicsMan_construct (replaced, host/replaced_functions.txt): on the PS2 it allocates 0x75E0 bytes tagged
 * "PS2GraphicsMan" and constructs a cPS2GraphicsMan. The host constructs the PC renderer (SSX3_GFX=null: the null one)
 * in the host heap, the game's heap keeping a 0x75E0-byte stand-in (round N0E: PlatHostObjectAlloc, host state out
 * of the rollback set); the base constructor publishes it in cGraphicsMan_TheGraphicsMan, and cSSXApp::init stores it
 * in GrMan and calls Init.
 */
extern "C" void* cGraphicsMan_construct(void)
{
    const char* which = GfxGetEnv("SSX3_GFX");
    if (which && !strcmp(which, "null"))
        return NullGraphicsManConstruct();
    void* mem = PlatHostObjectAlloc(sizeof(cPCGraphicsMan), 0x75E0, "PS2GraphicsMan", 0);
    return new (mem) cPCGraphicsMan;
}

// ---- the GS state of a draw -------------------------------------------------------------------------------------

/**
 * The ALPHA register value of blend mode @p mode (gsPacket_addAlpha's table: A bits 0-1, B 2-3, C 4-5, D 6-7, FIX in
 * the high word), or -1 for the modes whose data word retail leaves as it was (15, 18-20).
 */
static long long AlphaRegister(int mode, int fix)
{
    switch (mode) {
    case 0:
        return 0xAA;                            // (0 - 0) * FIX + 0: black (the PS2 draws nothing visible)
    case 1:
        return 0x2A;                            // Cs: opaque
    case 2:
        return 0x68 | (0x80LL << 32);           // Cs + Cd: additive
    case 3:
        return 0x6A;                            // Cd: the frame unchanged
    case 4:
        return 0x89;                            // Cd * As
    case 5:
        return 0x44;                            // (Cs - Cd) * As + Cd: the usual alpha blend
    case 6:
        return 0x46;                            // Cd - Cd * As
    case 7:
        return 0x48;                            // Cs * As + Cd
    case 8:
        return 0x81;                            // (Cd - Cs) * As
    case 9:
        return 0x42;                            // Cd - Cs * As
    case 10:
    case 21:
        return 0x49;                            // Cd * As + Cd
    case 11:
        return 0x64 | ((long long)fix << 32);   // (Cs - Cd) * FIX + Cd
    case 12:
        return 0x68 | ((long long)fix << 32);   // Cs * FIX + Cd
    case 13:
    case 14:
        return 0x88 | ((long long)fix << 32);   // Cs * As
    case 16:
        return 0x98;                            // Cs * Ad
    case 17:
        return 0x58;                            // Cs * Ad + Cd
    }
    return -1;
}

/**
 * The GS state cPS2DeferManager_writeStateChange derives from draw-state words @p w (context 1), with the texture's
 * function @p texFunc. Word 0: clamp bits 2-3, VU program 6-9, FIX 12-19. Word 1: alpha-sort 0-1, blend mode 2-6,
 * AREF 12-19, alpha test 20-21, Z mask 22, Z test 23-24. Word 2: scissor index 0-4, layer 5-9. Word 4: textures.
 */
static void StateFromDrawState(const unsigned int* w, const unsigned char* texFunc, sGfxRenderState* st)
{
    static long long sLastAlpha = 0x44;
    memset(st, 0, sizeof *st);
    int tex = (short)(w[4] & 0xFFFF);
    st->mTexture = (short)(tex >= 0 ? tex : -1);
    st->mTexFunc = tex >= 0 && tex < cNullGraphicsMan::kMaxTextures ? texFunc[tex] : kGfxTfxModulate;
    long long alpha = AlphaRegister((w[1] >> 2) & 0x1F, (w[0] >> 12) & 0xFF);
    if (alpha < 0) {
        static int sWarned;
        if (!sWarned++)
            HostLog("gfx", "blend mode %u: retail leaves the ALPHA data word unwritten; using the last one",
                    (w[1] >> 2) & 0x1F);
        alpha = sLastAlpha;
    }
    sLastAlpha = alpha;
    st->mBlend = 1;                             // PRIM.ABE: every 2D primitive here sets it
    st->mBlendA = (unsigned char)(alpha & 3);
    st->mBlendB = (unsigned char)((alpha >> 2) & 3);
    st->mBlendC = (unsigned char)((alpha >> 4) & 3);
    st->mBlendD = (unsigned char)((alpha >> 6) & 3);
    st->mBlendFix = (unsigned char)(alpha >> 32);
    // gsPacket_addTest: ATE on; ATST ALWAYS for 0 / 1, LESS for 2, GREATER for 3; AFAIL FB_ONLY; ZTE on, ZTST
    // GEQUAL for 1, GREATER for 0, ALWAYS otherwise
    int atest = (w[1] >> 20) & 3;
    st->mAlphaTest = 1;
    st->mAlphaFunc = atest == 2 ? kGfxAlphaLess : (atest == 3 ? kGfxAlphaGreater : kGfxAlphaAlways);
    st->mAlphaRef = (unsigned char)((w[1] >> 12) & 0xFF);
    st->mAlphaFail = kGfxAFailFbOnly;
    int ztest = (w[1] >> 23) & 3;
    st->mZTest = 1;
    st->mZFunc = ztest == 1 ? kGfxZGEqual : (ztest == 0 ? kGfxZGreater : kGfxZAlways);
    st->mZWrite = ((w[1] >> 22) & 1) == 0;
    // gsPacket_addClamp: 3 both, 1 T only, 2 S only, 0 repeat
    int clamp = (w[0] >> 2) & 3;
    st->mClampU = clamp == 3 || clamp == 2;
    st->mClampV = clamp == 3 || clamp == 1;
    st->mBilinear = 1;                          // TEX1 MMAG 1 for every texture cTextureMan builds
}

/** The GS RGBAQ word as the packet builders OR it together (an out-of-range channel spills into the next one). */
static unsigned int PackRgba(int r, int g, int b, int a)
{
    return (unsigned int)r | ((unsigned int)g << 8) | ((unsigned int)b << 16) | ((unsigned int)a << 24);
}

static void SetColour(sGfxVertex* v, unsigned int rgba)
{
    v->mR = (unsigned char)rgba;
    v->mG = (unsigned char)(rgba >> 8);
    v->mB = (unsigned char)(rgba >> 16);
    v->mA = (unsigned char)(rgba >> 24);
}

/** p * m, row vectors (the VU0 mtxApply of the PS2 code). */
static t4Vector Apply(const t4Matrix& m, float x, float y, float z, float w)
{
    t4Vector r;
    r.x = m.row[0].x * x + m.row[1].x * y + m.row[2].x * z + m.row[3].x * w;
    r.y = m.row[0].y * x + m.row[1].y * y + m.row[2].y * z + m.row[3].y * w;
    r.z = m.row[0].z * x + m.row[1].z * y + m.row[2].z * z + m.row[3].z * w;
    r.w = m.row[0].w * x + m.row[1].w * y + m.row[2].w * z + m.row[3].w * w;
    return r;
}

/** A screen-matrix result (x, y in pixels times w, z the GS depth times w) as a clip-space vertex (gfxdraw.h). */
static void ToClip(sGfxVertex* v, float sx, float sy, float sz, float sw)
{
    v->mX = sx / (kGfxScreenWidth * 0.5f) - sw;
    v->mY = sw - sy / (kGfxScreenHeight * 0.5f);
    v->mZ = sw - sz;
    v->mW = sw;
}

// ---- construction -----------------------------------------------------------------------------------------------

/**
 * The back end SSX3_GFX names: d3d11 (the default on Windows: the game window) or software (the default elsewhere:
 * headless, frames only with SSX3_FRAME_DIR). D3D11 falls back to software when it cannot start. @p name receives
 * the one made, for the log.
 */
static cGfxBackend* CreateBackend(const char** name)
{
    const char* which = GfxGetEnv("SSX3_GFX");
#ifdef _WIN32
    if (!which)
        which = "d3d11";
#endif
    if (which && !strcmp(which, "d3d11")) {
        cGfxBackend* b = GfxCreateD3D11Backend();
        if (b && GfxGetEnv("SSX3_FRAME_DIR_SW")) {
            *name = "D3D11 + software (SSX3_FRAME_DIR_SW)";
            return new cGfxTeeBackend(b, new cGfxSoftwareBackend("SSX3_FRAME_DIR_SW"));
        }
        if (b) {
            *name = "D3D11";
            return b;
        }
        HostLog("gfx", "the D3D11 back end cannot start: software back end");
    } else if (which && strcmp(which, "software")) {
        HostLog("gfx", "SSX3_GFX=%s: unknown (null, software, d3d11): software back end", which);
    }
    *name = "software";
    return new cGfxSoftwareBackend;
}

/**
 * Round F1_05: the semaphore cAppMan_mainLoop waits on between ticks (cPS2ExecutionMan::wait, its mSyncSema), 0
 * before the execution manager exists. The frame pacer presents its in-between pictures only while main waits on it.
 */
static int TickSema()
{
    cAppMan* app = cAppMan_TheAppMan;
    return app && app->ExecutionMan ? static_cast<cPS2ExecutionMan*>(app->ExecutionMan)->mSyncSema : 0;
}

cPCGraphicsMan::cPCGraphicsMan()
{
    memset(&mList, 0, sizeof mList);
    memset(&mFogScreenWorld, 0, sizeof mFogScreenWorld);
    memset(mTexFunc, kGfxTfxModulate, sizeof mTexFunc);
    mNumFrameViews = 0;
    mNumFrameScissors = 0;
    mBackend = GfxPaceWrap(CreateBackend(&mBackendName), TickSema);  // round F1: the settings' fps (framepace.h)
    sSunMan = this;                     // round F2: the sun hooks (GfxSunPlace, particles.cpp)
    const char* trace = GfxGetEnv("SSX3_GFX_TRACE");
    mTraceFrame = -1;
    if (trace) {
        mTraceFrame = 0;
        for (const char* c = trace; *c >= '0' && *c <= '9'; c++)
            mTraceFrame = mTraceFrame * 10 + (*c - '0');
    }
    memset(&mStats, 0, sizeof mStats);
    const char* stats = GfxGetEnv("SSX3_GFX_STATS");
    mStatsEvery = 0;
    for (const char* c = stats; c && *c >= '0' && *c <= '9'; c++)
        mStatsEvery = mStatsEvery * 10 + (*c - '0');
    mFrameHas3D = 0;
    mPresetsBuilt = 0;
    mTexUploads = mTexChains = mTexNoChain = 0;
    mTexReplaced = 0;
    mTexReplacedBytes = 0.0;
    memset(mTexLodK, 0, sizeof mTexLodK);
    mCharStamp = 0;
    mRecordOwner = 0;
    mRecordAtEye = 0;
    mFrameDir = GfxGetEnv("SSX3_FRAME_DIR");
    const char* every = GfxGetEnv("SSX3_FRAME_EVERY");
    mFrameEvery = 0;
    for (const char* c = every; c && *c >= '0' && *c <= '9'; c++)
        mFrameEvery = mFrameEvery * 10 + (*c - '0');
    if (mFrameEvery < 1)
        mFrameEvery = 1;
    GfxSetPatchHook(PatchHook, this);
    GfxSetPatchDrawHook(PatchDrawHook, this);
    mNumSparkle8x8 = mNumSparkleMixed = 0;
    memset(mFxViews, 0, sizeof mFxViews);
    mFxNumViews = 0;
    const char* fxLog = GfxGetEnv("SSX3_FX_LOG");
    mFxLog = 0;
    for (const char* c = fxLog; c && *c >= '0' && *c <= '9'; c++)
        mFxLog = mFxLog * 10 + (*c - '0');
    const char* uiLog = GfxGetEnv("SSX3_UI_LOG");
    mUiLog = 0;
    for (const char* c = uiLog; c && *c >= '0' && *c <= '9'; c++)
        mUiLog = mUiLog * 10 + (*c - '0');
    GfxSetZSampleHook(ZSampleHook, this);
    GfxSetFogHooks(FogAddHook, FogRenderHook, this);
    mNumTargets = mNumShadowBatches = mNumProjectors = 0;
    mShadowOpen = -1;
    mShadowVerts = new sGfxVertex[kMaxShadowVerts];
    mNumShadowVerts = 0;
    memset(&mShadowProj, 0, sizeof mShadowProj);
    memset(&mShadowScale, 0, sizeof mShadowScale);
    memset(&mShadowTrans, 0, sizeof mShadowTrans);
}

cPCGraphicsMan::~cPCGraphicsMan()
{
    if (sSunMan == this)
        sSunMan = 0;
    GfxSetPatchHook(0, 0);
    GfxSetPatchDrawHook(0, 0);
    GfxSetZSampleHook(0, 0);
    GfxSetFogHooks(0, 0, 0);
    delete[] mShadowVerts;
    delete mBackend;
    GfxDrawListFree(&mList);
}

void cPCGraphicsMan::Init()
{
    GFX_SLOT("Init", " ");
    HostLog("gfx", "PC renderer: %dx%d, %s back end (frames dumped with SSX3_FRAME_DIR, every SSX3_FRAME_EVERY)",
            kScreenWidth, kScreenHeight, mBackendName);
}

// ---- textures ---------------------------------------------------------------------------------------------------

/**
 * Round TH: the fonts' atlases as decoded at upload (textures named "font:"; the texels in the game's memory are gone
 * by the next frame, as versionlabel.h says), for textureRgba (pc/tracks/thumbs.cpp draws a course's name with them).
 */
namespace {
const int kKeptFonts = 4;
struct sKeptFont {
    int id, w, h;
    unsigned char* rgba;
} sKept[kKeptFonts];

void KeepFontTexture(int id, const char* name, const unsigned char* rgba, int w, int h)
{
    if (strncmp(name, "font:", 5) || !rgba || w <= 0 || h <= 0)
        return;
    int k = 0;
    while (k < kKeptFonts - 1 && sKept[k].rgba && sKept[k].id != id)
        k++;
    delete[] sKept[k].rgba;
    sKept[k].rgba = new unsigned char[(size_t)w * h * 4];
    memcpy(sKept[k].rgba, rgba, (size_t)w * h * 4);
    sKept[k].id = id, sKept[k].w = w, sKept[k].h = h;
}
} // namespace

/**
 * Decodes texture @p id from what the game described (level 0 at the GS's pow2 size) and gives it to the back end,
 * with its stored mip levels (round S3; TEXTURES.md §2: the shape's extra levels, each half the last) when it has
 * them and is a power of two on both sides, and the GS LOD bias mTexLodK[id] (TEX1.K / 16).
 */
void cPCGraphicsMan::uploadTexture(int id)
{
    if (!validTexture(id))
        return;
    const sTexture& t = mTextures[id];
    if (!t.mData) {
        mBackend->DestroyTexture(id);       // a render target or screen grab: no pixels yet (TODO(plat/gfx): P7)
        return;
    }
    sGfxTexSource src;
    src.mTexels = (const unsigned char*)t.mData;
    src.mClut = (const unsigned char*)t.mClut;
    src.mWidth = t.mWidth;
    src.mHeight = t.mHeight;
    src.mFormat = t.mFormat;
    src.mMipmaps = t.mMipmaps;
    int pw, ph;
    unsigned char* rgba = GfxDecodeTexture(&src, &pw, &ph);
    if (!rgba) {
        static unsigned int sWarned;
        if (!(sWarned & (1u << (t.mFormat & 31)))) {
            sWarned |= 1u << (t.mFormat & 31);
            HostLog("gfx", "texture %d \"%.8s\": format %d not decoded (%dx%d)", id, t.mName, t.mFormat, t.mWidth,
                    t.mHeight);
        }
        mBackend->DestroyTexture(id);
        return;
    }
    static const char* sTexDump = GfxGetEnv("SSX3_TEX_DUMP");   // debug: every upload as DIR/tex_ID_NAME.png
    if (sTexDump) {
        char path[512], name[9];
        int n = 0;
        for (; n < 8 && t.mName[n] > ' ' && t.mName[n] < 127 && t.mName[n] != '/' && t.mName[n] != '\\'; n++)
            name[n] = t.mName[n];
        name[n] = 0;
        snprintf(path, sizeof path, "%s/tex_%04d_%s.png", sTexDump, id, name);
        GfxWritePng(path, pw, ph, rgba, pw * 4, 0);
    }
    GfxVersionLabelNoteTexture(id, t.mName, rgba, pw, ph);    // round VS: the fonts' atlases (versionlabel.h)
    KeepFontTexture(id, t.mName, rgba, pw, ph);                 // round TH: ... and for textureRgba
    int levels = 1;
    unsigned char* chain = 0;
    if (t.mMipmaps > 0 && pw == t.mWidth && ph == t.mHeight)
        chain = GfxDecodeMipChain(&src, rgba, &levels);
    mTexUploads++;
    mTexChains += levels > 1;
    mTexNoChain += t.mMipmaps > 0 && levels <= 1;
    if (!replaceTexture(id, src, pw, ph, levels > 1 ? mTexLodK[id] : 0.0f))
        mBackend->CreateTexture(id, pw, ph, chain ? chain : rgba, levels, levels > 1 ? mTexLodK[id] : 0.0f);
    GfxFreeTexture(chain);
    GfxFreeTexture(rgba);
}

/**
 * The texture pack (texpack.h): texture @p id's PCSX2 name; when the pack has a replacement for it, the back end makes
 * the texture from that file instead (@p pw x @p ph: the GS size the game's UVs are normalised to; @p lodK its LOD
 * bias). SSX3_TEXPACK_LOG=file lists every name computed (the base level's, and with mips every level's) and whether
 * the pack and the dumps\ folder beside it hold it. @return 1 when the replacement was made
 */
int cPCGraphicsMan::replaceTexture(int id, const sGfxTexSource& src, int pw, int ph, float lodK)
{
    static const char* sLogPath = GfxGetEnv("SSX3_TEXPACK_LOG");
    static FILE* sLog;
    if (!GfxTexPackEnabled() && !sLogPath)
        return 0;
    sGfxTexName name, all;
    if (!GfxTexPackName(&src, 1, &name))
        return 0;
    int hasAll = src.mMipmaps > 0 && GfxTexPackName(&src, src.mMipmaps + 1, &all);
    int found = GfxTexPackFind(name);
    if (!found && hasAll && GfxTexPackFind(all))
        name = all, found = 1;
    if (sLogPath) {
        if (!sLog)
            sLog = fopen(sLogPath, "w");
        if (sLog) {
            char a[64], b[64];
            GfxTexPackFormat(name, a, sizeof a);
            b[0] = 0;
            if (hasAll)
                GfxTexPackFormat(all, b, sizeof b);
            fprintf(sLog, "%d %d %dx%d %d %s %s %d %.8s\n", id, src.mFormat, src.mWidth, src.mHeight, src.mMipmaps, a,
                    hasAll ? b : "-", found, mTextures[id].mName);
            fflush(sLog);
        }
    }
    if (!found)
        return 0;
    unsigned char* data = 0;
    unsigned int size = 0;
    int dds = 0;
    if (!GfxTexPackLoad(name, &data, &size, &dds))
        return 0;
    int ok = mBackend->CreateReplacement(id, data, size, dds, pw, ph, lodK);
    GfxFreeTexture(data);                       // free()
    mTexReplaced += ok;
    mTexReplacedBytes += ok ? size : 0;
    return ok;
}

unsigned char* cPCGraphicsMan::textureRgba(int id, int* w, int* h)
{
    for (int k = 0; k < kKeptFonts; k++)
        if (sKept[k].rgba && sKept[k].id == id) {
            size_t n = (size_t)sKept[k].w * sKept[k].h * 4;
            unsigned char* copy = (unsigned char*)__builtin_malloc(n);
            if (copy)
                memcpy(copy, sKept[k].rgba, n);
            *w = sKept[k].w, *h = sKept[k].h;
            return copy;
        }
    if (!validTexture(id) || !mTextures[id].mData)
        return 0;
    const sTexture& t = mTextures[id];
    sGfxTexSource src;
    src.mTexels = (const unsigned char*)t.mData;
    src.mClut = (const unsigned char*)t.mClut;
    src.mWidth = t.mWidth;
    src.mHeight = t.mHeight;
    src.mFormat = t.mFormat;
    src.mMipmaps = t.mMipmaps;
    return GfxDecodeTexture(&src, w, h);        // the power-of-two image, the texels at its top left
}

/** Round TH: cPCGraphicsMan::textureRgba of the game's renderer (0 with the null one). */
extern "C" unsigned char* GfxTextureRgba(int id, int* w, int* h)
{
    return cPCGraphicsMan::sSunMan ? cPCGraphicsMan::sSunMan->textureRgba(id, w, h) : 0;
}

/** The GS LOD bias of a texture with @p mipmaps levels (cTextureMan_AddTexture: K -185 with mips, 0 without), / 16. */
static float DefaultLodK(unsigned int mipmaps)
{
    return mipmaps ? -185.0f / 16.0f : 0.0f;
}

/**
 * AddTexture: as the null renderer, then the upload. A mipmapped shape with a non-zero centerx gets the PS2's own LOD
 * bias (cPS2GraphicsMan::AddTexture: K = -16 log2(240 / (centerx / 16384)), clamped to -2047 .. -135).
 */
int cPCGraphicsMan::AddTexture(const SHAPE* shape, const char* name, int lockType, int copyMem, int bindId)
{
    int id = cNullGraphicsMan::AddTexture(shape, name, lockType, copyMem, bindId);
    mTexFunc[id] = kGfxTfxModulate;
    const SHAPEIMAGE* src = (const SHAPEIMAGE*)shape;
    mTexLodK[id] = DefaultLodK((unsigned int)src->flags >> 28);
    if ((src->flags & 0xF0000000) != 0 && src->centerx != 0) {
        double v = (double)(240.0f / ((float)src->centerx * 6.1035156e-05f));
        v = -(__builtin_log(v) * 1.4426950408889634) * 16.0;
        int k = v == v ? (int)v : 0x7FFFFFFF;  // a negative centerx: NaN, which the EE's cvt.w.d makes 0x7FFFFFFF
        k = k < -0x7FF ? -0x7FF : (k > -135 ? -135 : k);
        mTexLodK[id] = (float)k / 16.0f;
    }
    GfxPromptNoteTexture(id, shape);
    uploadTexture(id);
    return id;
}

int cPCGraphicsMan::AddTexture1(const char* data, const char* name, unsigned int width, unsigned int height,
                                unsigned int mipmaps, int texelType, int clutType, const char* clut, int lockType,
                                int copyMem, int bindId)
{
    int id = cNullGraphicsMan::AddTexture1(data, name, width, height, mipmaps, texelType, clutType, clut, lockType,
                                           copyMem, bindId);
    mTexFunc[id] = kGfxTfxModulate;
    mTexLodK[id] = DefaultLodK(mipmaps);
    GfxPromptNoteTexture(id, 0);
    uploadTexture(id);
    return id;
}

void cPCGraphicsMan::SetNewTextureData(int texId, const SHAPE* shape, int copyMem)
{
    cNullGraphicsMan::SetNewTextureData(texId, shape, copyMem);
    GfxPromptNoteTexture(texId, shape);
    uploadTexture(texId);
}

void cPCGraphicsMan::SetNewTextureData1(int texId, const char* data, unsigned int width, unsigned int height,
                                        unsigned int mipmaps, int texelType, int clutType, const char* clut,
                                        int copyMem)
{
    cNullGraphicsMan::SetNewTextureData1(texId, data, width, height, mipmaps, texelType, clutType, clut, copyMem);
    GfxPromptNoteTexture(texId, 0);
    uploadTexture(texId);
}

void cPCGraphicsMan::RemoveTexture(int texId)
{
    if (validTexture(texId))
        mBackend->DestroyTexture(texId);
    for (int k = 0; k < mNumTargets; k++)
        if (mTargets[k].mTexture == texId)
            mTargets[k] = mTargets[--mNumTargets];     // a rider's shadow texture (~cPlayerShadow)
    GfxPromptForgetTexture(texId);
    cNullGraphicsMan::RemoveTexture(texId);
}

void cPCGraphicsMan::RemoveScreenGrabTexture(tScreenGrabHandle& handle)
{
    if (validTexture(handle.mTextureId))
        mBackend->DestroyTexture(handle.mTextureId);
    cNullGraphicsMan::RemoveScreenGrabTexture(handle);
}

void cPCGraphicsMan::SetTextureFunction(int texId, int tfx)
{
    if (texId >= 0 && texId < kMaxTextures)
        mTexFunc[texId] = (unsigned char)(tfx & 3);
}

// ---- the draw list ----------------------------------------------------------------------------------------------

/** cPS2GraphicsMan::computeMatrices' mScreenWorld: the current view, then the viewport's screen matrix. */
t4Matrix cPCGraphicsMan::screenWorld() const
{
    const t4Matrix& view = mViewStack[mViewDepth];
    const t4Matrix& screen = mViewport.mScreen;
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Apply(screen, view.row[i].x, view.row[i].y, view.row[i].z, view.row[i].w);
    return r;
}

/** The frame's view-state index (cPS2DeferManager_findOrAddViewState): equal transforms share one. */
int cPCGraphicsMan::viewIndex(const t4Matrix& m)
{
    for (int i = 0; i < mNumFrameViews; i++)
        if (!memcmp(&mFrameViews[i], &m, sizeof m))
            return i;
    if (mNumFrameViews == kMaxFrameViews)
        return kMaxFrameViews - 1;
    mFrameViews[mNumFrameViews] = m;
    return mNumFrameViews++;
}

/** The frame's scissor index (cPS2DeferManager_findOrAddScissor). */
int cPCGraphicsMan::scissorIndex()
{
    const int* sc = mViewport.mScissor;
    for (int i = 0; i < mNumFrameScissors; i++)
        if (!memcmp(mFrameScissors[i], sc, sizeof mFrameScissors[i]))
            return i;
    if (mNumFrameScissors == kMaxFrameScissors)
        return kMaxFrameScissors - 1;
    memcpy(mFrameScissors[mNumFrameScissors], sc, sizeof mFrameScissors[0]);
    return mNumFrameScissors++;
}

/**
 * Queues a draw of @p numVertices with the current draw state, as the PS2 slots queue a defer record: the scissor
 * index goes into word 2 of the game's current draw state, then the state is copied with the view index. Round AR1:
 * under a perspective viewport the draw is marked projected (sGfxDraw::mProjected: its callers place it through
 * screenWorld), so it stays in the 3D space whatever its layer.
 */
sGfxVertex* cPCGraphicsMan::addDraw(int numVertices, int perspective)
{
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x1Fu) | (unsigned int)(scissorIndex() & 0x1F);
    unsigned int words[5];
    memcpy(words, ds->m_bitGroups, sizeof ds->m_bitGroups);
    memcpy(&words[4], &ds->m_textureState, sizeof words[4]);
    sGfxVertex* v = GfxDrawListAdd(&mList, stateFor(perspective), numVertices, words, viewIndex(screenWorld()));
    if (v)
        mList.mDraws[mList.mNumDraws - 1].mProjected = !mViewport.mOrthographic;
    return v;
}

/**
 * Round FX1: with GfxPaceKeep (fps not native), tags the draws from @p firstDraw on as projected by @p sw
 * (sGfxDraw::mProj), so the pacer can re-project them in the pictures between ticks. Orthographic viewports (the
 * 2D) are left untagged, as is everything at fps native.
 */
void cPCGraphicsMan::tagProj(const t4Matrix& sw, int firstDraw)
{
    if (mList.mNumDraws <= firstDraw || mViewport.mOrthographic || !GfxPaceKeep())
        return;
    int proj = GfxDrawListAddProj(&mList, (const float(*)[4]) & sw.row[0].x);
    for (int i = firstDraw < 0 ? 0 : firstDraw; i < mList.mNumDraws; i++)
        mList.mDraws[i].mProj = proj;
}

/** The GS state an immediate draw queued now would get (addDraw): the current draw state and the viewport scissor. */
sGfxRenderState cPCGraphicsMan::stateFor(int perspective)
{
    sDrawState* ds = m_pCurrentDrawState;
    unsigned int words[5];
    memcpy(words, ds->m_bitGroups, sizeof ds->m_bitGroups);
    memcpy(&words[4], &ds->m_textureState, sizeof words[4]);
    sGfxRenderState st;
    StateFromDrawState(words, mTexFunc, &st);
    st.mPerspective = (unsigned char)perspective;
    const int* sc = mViewport.mScissor;
    st.mScissor[0] = (short)sc[0];
    st.mScissor[1] = (short)sc[1];
    st.mScissor[2] = (short)(sc[0] + sc[2] - 1);
    st.mScissor[3] = (short)(sc[1] + sc[3] - 1);
    return st;
}

/** A GS SPRITE between two corners (screen pixels), flat colour @p rgba, as two triangles. */
void cPCGraphicsMan::addSprite(const sCorner& c0, const sCorner& c1, unsigned int rgba)
{
    sGfxVertex* v = addDraw(6, 0);
    if (!v)
        return;
    const sCorner* xs[4][2] = {{&c0, &c0}, {&c1, &c0}, {&c0, &c1}, {&c1, &c1}};    // (x, u) from [0], (y, v) [1]
    sGfxVertex quad[4];
    for (int i = 0; i < 4; i++) {
        ToClip(&quad[i], xs[i][0]->mX, xs[i][1]->mY, c1.mZ, 1.0f);
        quad[i].mU = xs[i][0]->mU;
        quad[i].mV = xs[i][1]->mV;
        SetColour(&quad[i], rgba);
    }
    v[0] = quad[0], v[1] = quad[1], v[2] = quad[2];
    v[3] = quad[1], v[4] = quad[3], v[5] = quad[2];
}

// ---- drawing ----------------------------------------------------------------------------------------------------

/**
 * Chain 3's tri-strip kernel (0x12B0 / 0x12B8; RENDERER3D.md "S6 results") on @p numVerts strip vertices: each one
 * through the view and the screen matrix, RGBAQ from its colour words (low byte each), ST / Q = (u, v) / one. Queued
 * with the current draw state (program bits 3); @return the draw (its state may be adjusted), or 0.
 */
sGfxDraw* cPCGraphicsMan::addStrip(const tBxVertex* src, int numVerts)
{
    if (numVerts < 3)
        return 0;
    sDrawState* ds = m_pCurrentDrawState;
    unsigned int w0 = ds->m_bitGroups[0], w3 = ds->m_bitGroups[3];
    ds->m_bitGroups[0] = (w0 & ~0x3C0u) | 0xC0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    t4Matrix m = screenWorld();
    sGfxVertex* out = addDraw((numVerts - 2) * 3, !mViewport.mOrthographic);
    ds->m_bitGroups[0] = w0, ds->m_bitGroups[3] = w3;
    if (!out)
        return 0;
    tagProj(m, mList.mNumDraws - 1);
    for (int i = 0; i + 2 < numVerts; i++)
        for (int k = 0; k < 3; k++) {
            const tBxVertex& s = src[i + k];
            t4Vector p = Apply(m, s.p.x, s.p.y, s.p.z, s.p.w);
            sGfxVertex* v = out++;
            ToClip(v, p.x, p.y, p.z, p.w);
            float q = s.one != 0.0f ? 1.0f / s.one : 1.0f;
            v->mU = s.u * q;
            v->mV = s.v * q;
            v->mR = (unsigned char)s.r, v->mG = (unsigned char)s.g, v->mB = (unsigned char)s.b;
            v->mA = (unsigned char)s.a;
        }
    return &mList.mDraws[mList.mNumDraws - 1];
}

/**
 * RenderTriStrip (cPS2GraphicsMan::RenderTriStrip): the tri-strip kernel (addStrip). The draw state's program bits
 * are 3 while the record is queued, and cleared after.
 */
void cPCGraphicsMan::RenderTriStrip(int numVerts, tBxVertex* src, int isStatic)
{
    GFX_SLOT("RenderTriStrip", "%d, %p, %d", numVerts, (void*)src, isStatic);
    if (numVerts < 3)
        return;
    sDrawState* ds = m_pCurrentDrawState;
    if (promptStrip(src, numVerts)) {   // round K1: a button picture, drawn as the player's controller / keys
        ds->m_bitGroups[0] &= ~0x3C0u;
        ds->m_bitGroups[3] &= 0xC0000000u;
        return;
    }
    sGfxDraw* d = addStrip(src, numVerts);
    if (d && d->mProj >= 0)             // round J1: the strip between ticks, in world space (ribbons.cpp)
        GfxStripTag(&mList, src, numVerts, __builtin_return_address(0));
    ds->m_bitGroups[0] &= ~0x3C0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
}

/**
 * RenderIndexedTriList (cPS2GraphicsMan_RenderIndexedTriList, transformed on the EE): (p + offset) through the view
 * and the screen matrix. Untextured: 3 * @p numTris indices, RGB as given and alpha halved. Textured: retail's loop
 * runs only @p numTris times (one index each, colours halved) while the GIF tag claims 3 * numTris vertices; only
 * those first vertices are known (the rest is stale packet memory), so only their whole triangles are drawn.
 */
void cPCGraphicsMan::RenderIndexedTriList(int numTris, int numVerts, const unsigned char* indices,
                                          const t3Vector* p, const t2Vector* uv, const tARGB* colour,
                                          const t3Vector& offset)
{
    GFX_SLOT("RenderIndexedTriList", "%d, %d", numTris, numVerts);
    if (numTris <= 0)
        return;
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0xC0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    bool textured = ds->m_textureState.m_texid[0] >= 0;
    int n = textured ? numTris / 3 * 3 : numTris * 3;
    if (textured) {
        static int sWarned;
        if (!sWarned++)
            HostLog("gfx", "RenderIndexedTriList textured (%d tris): retail sends only %d valid vertices", numTris,
                    numTris);
    }
    t4Matrix m = screenWorld();
    sGfxVertex* out = n ? addDraw(n, 0) : 0;
    if (out)
        tagProj(m, mList.mNumDraws - 1);
    for (int i = 0; out && i < n; i++) {
        int idx = indices[i];
        t4Vector s = Apply(m, p[idx].x + offset.x, p[idx].y + offset.y, p[idx].z + offset.z, 1.0f);
        float q = 1.0f / s.w;          // the EE divides by w; the GS gets screen coordinates and Q = 1
        sGfxVertex* v = out + i;
        ToClip(v, s.x * q, s.y * q, s.z * q, 1.0f);
        const tARGB& c = colour[idx];
        if (textured) {
            v->mU = uv ? uv[idx].x : 0.0f;
            v->mV = uv ? uv[idx].y : 0.0f;
            SetColour(v, PackRgba((int)(c.R * 0.5f), (int)(c.G * 0.5f), (int)(c.B * 0.5f), (int)(c.A * 0.5f)));
        } else {
            v->mU = v->mV = 0.0f;
            SetColour(v, PackRgba((int)c.R, (int)c.G, (int)c.B, (int)(c.A * 0.5f)));
        }
    }
    ds->m_bitGroups[0] &= ~0x3C0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
}

/**
 * DrawSprite (cPS2GraphicsMan_DrawSprite): a screen-aligned GS SPRITE centred on @p pos (through the view and the
 * screen matrix, divided by w), half size scaled by the screen matrix's x / y scale and 1 / w; colour * 128.
 */
void cPCGraphicsMan::DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                const t2Vector& uv1, const tARGB& colour)
{
    GFX_SLOT("DrawSprite", "(%g, %g, %g), (%g, %g)", pos.x, pos.y, pos.z, halfSize.x, halfSize.y);
    t4Vector c = Apply(screenWorld(), pos.x, pos.y, pos.z, pos.w);
    if (c.w <= 0.0f)
        return;                         // behind the camera (retail's outcodes reject it)
    float q = 1.0f / c.w;
    float hx = mViewport.mScreen.row[0].x * halfSize.x * q;
    float hy = mViewport.mScreen.row[1].y * halfSize.y * q;
    sCorner lo = {c.x * q - hx, c.y * q - hy, c.z * q, uv0.x, uv0.y};
    sCorner hi = {c.x * q + hx, c.y * q + hy, c.z * q, uv1.x, uv1.y};
    int first = mList.mNumDraws;
    addSprite(lo, hi, PackRgba((int)(colour.R * 128.0f), (int)(colour.G * 128.0f), (int)(colour.B * 128.0f),
                               (int)(colour.A * 128.0f)));
    tagProj(screenWorld(), first);
}

/**
 * DrawRotatedSprite: the sprite's corners turned by @p rotationRads about its centre on the screen.
 * TODO(plat/gfx): check against cPS2GraphicsMan_DrawRotatedSprite (no C yet: @p numPass, the corner order).
 */
void cPCGraphicsMan::DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                       const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass)
{
    GFX_SLOT("DrawRotatedSprite", "(%g, %g, %g), %g, %d", pos.x, pos.y, pos.z, rotationRads, numPass);
    t4Vector c = Apply(screenWorld(), pos.x, pos.y, pos.z, pos.w);
    if (c.w <= 0.0f)
        return;
    float q = 1.0f / c.w;
    float hx = mViewport.mScreen.row[0].x * halfSize.x * q;
    float hy = mViewport.mScreen.row[1].y * halfSize.y * q;
    float s = __builtin_sinf(rotationRads), co = __builtin_cosf(rotationRads);
    static const float kSign[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
    sGfxVertex quad[4];
    unsigned int rgba = PackRgba((int)(colour.R * 128.0f), (int)(colour.G * 128.0f), (int)(colour.B * 128.0f),
                                 (int)(colour.A * 128.0f));
    for (int i = 0; i < 4; i++) {
        float dx = kSign[i][0] * hx, dy = kSign[i][1] * hy;
        ToClip(&quad[i], c.x * q + dx * co - dy * s, c.y * q + dx * s + dy * co, c.z * q, 1.0f);
        quad[i].mU = kSign[i][0] < 0 ? uv0.x : uv1.x;
        quad[i].mV = kSign[i][1] < 0 ? uv0.y : uv1.y;
        SetColour(&quad[i], rgba);
    }
    sGfxVertex* v = addDraw(6, 0);
    if (v) {
        v[0] = quad[0], v[1] = quad[1], v[2] = quad[2];
        v[3] = quad[1], v[4] = quad[3], v[5] = quad[2];
        tagProj(screenWorld(), mList.mNumDraws - 1);
    }
}

// ---- pc/ui's text (round H8, uipass.h) ---------------------------------------------------------------------------

int GfxUiTextMark(int mark[2])
{
    cPCGraphicsMan* gm = cPCGraphicsMan::sSunMan;   // the live PC renderer (0: the null one)
    if (!gm)
        return 0;
    mark[0] = gm->frameList().mNumDraws;
    mark[1] = gm->frameList().mNumVertices;
    return 1;
}

int GfxUiTextTake(const int mark[2], sGfxUiText* into)
{
    cPCGraphicsMan* gm = cPCGraphicsMan::sSunMan;
    if (!gm)
        return 0;
    sGfxDrawList& l = gm->frameList();
    int draws = l.mNumDraws - mark[0], verts = l.mNumVertices - mark[1];
    if (draws <= 0 || verts < 0 || mark[0] < 0 || mark[1] < 0)
        return 0;
    // the frame's own arrays only grow; the draws since the mark are this text's (the views and projections they
    // interned stay: shared, and unused by orthographic 2D)
    int nd = into->mNumDraws + draws, nv = into->mNumVertices + verts;
    if (nd > into->mMaxDraws) {
        int n = into->mMaxDraws ? into->mMaxDraws : 256;
        while (n < nd)
            n *= 2;
        sGfxDraw* d = new sGfxDraw[n];
        if (into->mNumDraws)
            memcpy(d, into->mDraws, sizeof(sGfxDraw) * (size_t)into->mNumDraws);
        delete[] into->mDraws;
        into->mDraws = d, into->mMaxDraws = n;
    }
    if (nv > into->mMaxVertices) {
        int n = into->mMaxVertices ? into->mMaxVertices : 1024;
        while (n < nv)
            n *= 2;
        sGfxVertex* v = new sGfxVertex[n];
        if (into->mNumVertices)
            memcpy(v, into->mVertices, sizeof(sGfxVertex) * (size_t)into->mNumVertices);
        delete[] into->mVertices;
        into->mVertices = v, into->mMaxVertices = n;
    }
    for (int i = 0; i < draws; i++) {
        sGfxDraw d = l.mDraws[mark[0] + i];
        d.mFirstVertex = into->mNumVertices + (d.mFirstVertex - mark[1]);
        into->mDraws[into->mNumDraws + i] = d;
    }
    if (verts > 0)
        memcpy(into->mVertices + into->mNumVertices, l.mVertices + mark[1], sizeof(sGfxVertex) * (size_t)verts);
    into->mNumDraws = nd, into->mNumVertices = nv;
    l.mNumDraws = mark[0];
    l.mNumVertices = mark[1];
    return draws;
}

/** cFont's glyph lookup (Find9028 in render/particle.cpp): linear range, binary search above, the missing glyph. */
static const tGlyph* FindGlyph(const cFont& f, int code)
{
    if (code < f.FirstCode)
        return 0;
    if (code <= f.LastLinearCode)
        return f.Glyphs + code - f.FirstCode;
    int lo = f.LastLinearCode - f.FirstCode, hi = f.NumGlyphs;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        const tGlyph* g = f.Glyphs + mid;
        if (code == g->code)
            return g;
        if (code < g->code)
            hi = mid;
        else
            lo = mid + 1;
    }
    return f.MissingGlyph;
}

/**
 * DrawString3D / DrawString3D1 (cPS2GraphicsMan_DrawString3D1): one flat textured SPRITE per glyph; colour R, G, B
 * * 204 and A * 128. In an orthographic viewport the corners go through the screen matrix's scale and offset alone
 * (no view); otherwise each glyph centre goes through the view and the screen matrix with a divide by w.
 */
template <class tChar>
void cPCGraphicsMan::drawString(cFont& font, float x, float y, const tChar* str, float xscale, float yscale,
                                float iwidth, float iheight, const tARGB& colour, float depth)
{
    if (!str)
        return;
    const t4Matrix& sm = mViewport.mScreen;
    unsigned int rgba = PackRgba((int)(colour.R * 204.0f), (int)(colour.G * 204.0f), (int)(colour.B * 204.0f),
                                 (int)(colour.A * 128.0f));
    t4Matrix m = screenWorld();
    int first = mList.mNumDraws;
    for (; *str; str++) {
        const tGlyph* g = FindGlyph(font, (int)*str);
        if (!g)
            continue;
        sCorner c0, c1;
        c0.mU = g->u * iwidth;
        c0.mV = g->v * iheight;
        c1.mU = (g->u + g->width) * iwidth;
        c1.mV = (g->v + g->height) * iheight;
        if (mViewport.mOrthographic) {
            c0.mX = (x + g->xoffset * xscale) * sm.row[0].x + sm.row[3].x;
            c0.mY = (y + g->yoffset * yscale) * sm.row[1].y + sm.row[3].y;
            c1.mX = c0.mX + g->width * xscale * sm.row[0].x;
            c1.mY = c0.mY + g->height * yscale * sm.row[1].y;
            c0.mZ = c1.mZ = sm.row[2].z * depth + sm.row[3].z;
        } else {
            float hw = g->width * xscale * 0.5f, hh = g->height * yscale * 0.5f;
            t4Vector c = Apply(m, x + g->xoffset * xscale + hw, y + g->yoffset * yscale + hh, depth, 1.0f);
            float q = 1.0f / c.w;
            float dx = sm.row[0].x * hw * q, dy = sm.row[1].y * hh * q;
            c0.mX = c.x * q - dx, c0.mY = c.y * q - dy;
            c1.mX = c.x * q + dx, c1.mY = c.y * q + dy;
            c0.mZ = c1.mZ = c.z * q;
        }
        addSprite(c0, c1, rgba);
        x += g->advance * xscale;
    }
    tagProj(m, first);              // (not in an orthographic viewport: those corners are the screen's)
}

void cPCGraphicsMan::DrawString3D(cFont& font, float x, float y, const char* str, float xscale, float yscale,
                                  float iwidth, float iheight, const tARGB& colour, float depth)
{
    GFX_SLOT("DrawString3D", "%g, %g, \"%.40s\", %g, %g", x, y, str ? str : "", xscale, yscale);
    drawString(font, x, y, (const unsigned char*)str, xscale, yscale, iwidth, iheight, colour, depth);
}

void cPCGraphicsMan::DrawString3D1(cFont& font, float x, float y, const unsigned short* str, float xscale,
                                   float yscale, float iwidth, float iheight, const tARGB& colour, float depth)
{
    GFX_SLOT("DrawString3D1", "%g, %g, %g, %g", x, y, xscale, yscale);
    drawString(font, x, y, str, xscale, yscale, iwidth, iheight, colour, depth);
}

// ---- 3D records -------------------------------------------------------------------------------------------------

/**
 * The current 3D view in the draw list (interned): world -> this list's clip space, from the PS2's own projection.
 * The net matrix gives GL-style clip coordinates c; cPS2GraphicsMan::projectToScreen takes them to GS pixels as
 * mScreenScale * c / w + mScreenOffset (the VU path: x at the window centre + 2047.5, half a pixel left of the screen
 * matrix's 2048), and GetScreenCoord's screen origin is (2048 - 320, 2048 - 224). So list x / w = (GS x - 1728) / 320
 * - 1, y / w = 1 - (GS y - 1824) / 224 and z / w = 1 - GS Z / (2^24 - 1): linear in c, one matrix after the net one.
 * A new view's camera goes into mFrameCameras for the frame file. @return the view index, or -1
 */
int cPCGraphicsMan::recordView()
{
    updateMatrices();
    const sProjection& pr = mViewport.mProj;
    const float halfW = kGfxScreenWidth * 0.5f, halfH = kGfxScreenHeight * 0.5f;
    const float originX = 2048.0f - halfW, originY = 2048.0f - halfH;
    float k[4][4];
    memset(k, 0, sizeof k);
    k[0][0] = pr.mScreenScale.x / halfW;
    k[3][0] = (pr.mScreenOffset.x - originX) / halfW - 1.0f;
    k[1][1] = -pr.mScreenScale.y / halfH;
    k[3][1] = 1.0f - (pr.mScreenOffset.y - originY) / halfH;
    k[2][2] = -pr.mScreenScale.z / (float)kZRange;
    k[3][2] = 1.0f - pr.mScreenOffset.z / (float)kZRange;
    k[3][3] = 1.0f;
    float clip[4][4];
    for (int i = 0; i < 4; i++) {
        const t4Vector& n = mNetMatrix.row[i];
        float row[4] = {n.x, n.y, n.z, n.w};
        for (int j = 0; j < 4; j++)
            clip[i][j] = row[0] * k[0][j] + row[1] * k[1][j] + row[2] * k[2][j] + row[3] * k[3][j];
    }
    int before = mList.mNumViews;
    int view = GfxDrawListAddView(&mList, clip);
    if (view >= 0 && view == before && view < kMaxFrameViews) {
        sFrameCamera& cam = mFrameCameras[view];
        cam.mView = mViewStack[mViewDepth];
        cam.mWindow = mViewport.mWindow;
        cam.mFov = mViewport.mFov;
        cam.mMinZ = mViewport.mMinZ;
        cam.mMaxZ = mViewport.mMaxZ;
        cam.mZBias = mViewport.mZBias;
        cam.mOrthographic = mViewport.mOrthographic;
        cam.mNet = mNetMatrix;
        cam.mScreenWorld = mScreenWorld;
        cam.mGuard = mGuardBandMatrix;
        cam.mProj = pr;
    }
    return view;
}

/**
 * The draw-state words a 3D record is sorted by: the game's current draw state (layer, blend, alpha sort, textures)
 * with this viewport's scissor index in word 2 and VU program @p program in word 0 bits 6-9 (3: models, chain 3; 1 /
 * 2: uniform / mixed patches, chains 1 / 2), as the PS2's defer record would carry it.
 */
void cPCGraphicsMan::sortWords(unsigned int program, unsigned int* words)
{
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x1Fu) | (unsigned int)(scissorIndex() & 0x1F);
    memcpy(words, ds->m_bitGroups, sizeof ds->m_bitGroups);
    memcpy(&words[4], &ds->m_textureState, sizeof words[4]);
    words[0] = (words[0] & ~0x3C0u) | (program << 6);
}

/** Appends a record sorted by @p words, in the current view; its wireframe state is opaque with no Z test or write. */
sGfxRecord* cPCGraphicsMan::addRecord(const unsigned int* words)
{
    int view = recordView();
    if (view < 0)
        return 0;
    sGfxRenderState st;
    memset(&st, 0, sizeof st);
    st.mTexture = -1;
    st.mZFunc = kGfxZAlways;
    const int* sc = mViewport.mScissor;
    st.mScissor[0] = (short)sc[0];
    st.mScissor[1] = (short)sc[1];
    st.mScissor[2] = (short)(sc[0] + sc[2] - 1);
    st.mScissor[3] = (short)(sc[1] + sc[3] - 1);
    sGfxRecord* r = GfxDrawListAddRecord(&mList, st, words, viewIndex(screenWorld()));
    if (r)
        r->mView = view;
    return r;
}

// ---- world models (round S3: the draft's RenderModel with draw records for its DMA) -------------------------------

extern t4Matrix t4mat_Identity;
extern int cRenderToggles_m_DisableMeshReflection;

namespace {

/** A mesh context record as RenderModel reads it (sMeshCtx_RM in the draft). */
struct sRmContext {
    short mMaterial;
    unsigned short mFlags;
    int mDmaOffset;
};

/** A material record as RenderModel reads it (sMatRec_RM: textures for contexts 1 / 2, flags at +0xC). */
struct sRmMaterial {
    short mTex0;
    short mTex1;
    char mPad[8];
    unsigned int mFlags;
};

/** Row-vector product @p a x @p b (apply a, then b); the draft's Mul_RM(b, a). @p d may not alias. */
void MatMul(const t4Matrix& a, const t4Matrix& b, t4Matrix* d)
{
    for (int i = 0; i < 4; i++) {
        const t4Vector& r = a.row[i];
        float* o = &d->row[i].x;
        for (int j = 0; j < 4; j++)
            o[j] = r.x * (&b.row[0].x)[j] + r.y * (&b.row[1].x)[j] + r.z * (&b.row[2].x)[j] + r.w * (&b.row[3].x)[j];
    }
}

/** The draft's ScaleRows_RM: row i of @p m times component i of @p v. */
t4Matrix ScaleRows(const t4Matrix& m, const t4Vector& v)
{
    t4Matrix d = m;
    const float* s = &v.x;
    for (int i = 0; i < 4; i++) {
        d.row[i].x *= s[i], d.row[i].y *= s[i], d.row[i].z *= s[i], d.row[i].w *= s[i];
    }
    return d;
}

/** The draft's state-word update: *@p w = (*@p w & @p keep) | @p set. */
void SetW(unsigned int* w, int keep, int set)
{
    *w = (unsigned int)(((int)*w & keep) | set);
}

} // namespace

/**
 * The three preset draw states (cPS2DeferManager::buildPresetStates, render/bxps2deferman.cpp): the default draw state
 * edited as the PS2 does, words 0-3. RenderModel files a context under preset @p k when the caller's flags have 0x800
 * (single-view world instances: cGame::renderModels' 0xC00).
 */
const unsigned int* cPCGraphicsMan::presetWords(int k)
{
    if (!mPresetsBuilt) {
        unsigned int w[4];
        memcpy(w, gPcDefaultDrawState.m_bitGroups, sizeof w);
        struct sSet {
            int mWord;
            unsigned int mMask;
            int mShift;
            unsigned int mValue;
        };
        static const sSet kFirst[] = {{1, 0x3, 0, 0}, {2, 0x1FFFFC00, 10, 0}, {1, 0x1800000, 23, 1},
                                      {1, 0x300000, 20, 0}, {1, 0xFF000, 12, 20}, {0, 0x30, 4, 3}, {0, 0x3C0, 6, 3},
                                      {1, 0x7C, 2, 1}, {1, 0xF80, 7, 17}};
        static const sSet kThird[] = {{1, 0x7C, 2, 5}, {1, 0xF80, 7, 3}, {1, 0x3, 0, 1}, {2, 0x1FFFFC00, 10, 0},
                                      {1, 0x1800000, 23, 1}, {1, 0x300000, 20, 3}, {1, 0xFF000, 12, 92}};
        for (unsigned int i = 0; i < sizeof kFirst / sizeof kFirst[0]; i++) {
            const sSet& e = kFirst[i];
            w[e.mWord] = (w[e.mWord] & ~e.mMask) | ((e.mValue << e.mShift) & e.mMask);
        }
        memcpy(mPresets[0], w, sizeof w);
        w[1] = (w[1] & ~0xF80u) | (2u << 7);
        memcpy(mPresets[1], w, sizeof w);
        for (unsigned int i = 0; i < sizeof kThird / sizeof kThird[0]; i++) {
            const sSet& e = kThird[i];
            w[e.mWord] = (w[e.mWord] & ~e.mMask) | ((e.mValue << e.mShift) & e.mMask);
        }
        memcpy(mPresets[2], w, sizeof w);
        mPresetsBuilt = 1;
    }
    return mPresets[k];
}

/** The draft's Depth_RM: the net matrix's w of @p p, times mSortZScale.w, clamped to 0 .. mSortZScale.x, 16 bits. */
int cPCGraphicsMan::depthKey(const t4Vector& p)
{
    updateMatrices();
    const t4Matrix& n = mNetMatrix;
    float w = n.row[0].w * p.x + n.row[1].w * p.y + n.row[2].w * p.z + n.row[3].w * p.w;
    const t4Vector& sz = mViewport.mProj.mSortZScale;
    float depth = w * sz.w;
    depth = depth < 0.0f ? 0.0f : (depth > sz.x ? sz.x : depth);
    return (int)depth & 0xFFFF;
}

/** The draft's SetDepth_RM on the current draw state: alpha-sort mode 2 keyed by @p z. */
void cPCGraphicsMan::setDepth(int z)
{
    unsigned int* w = m_pCurrentDrawState->m_bitGroups;
    SetW(&w[1], ~3, 2);
    SetW(&w[2], (int)0xE00003FF, (z << 10) & 0x1FFFFC00);
}

/**
 * Queues mesh context @p c of @p mesh as one draw record: sorted by draw-state words @p words (a preset's or the
 * current state's; this viewport's scissor index goes into word 2, the context's textures into word 4, VU program
 * 3), drawn with the GS state they give (StateFromDrawState) through object matrix @p object in the current view,
 * coloured by @p colours (4 bytes per vertex of the context) or white (0x80). @p uvMode / @p texMat: the texgen
 * (sGfxRecord::mUvMode: 2 the UV matrix, 8 the normal array). @p pass2 (round V1, addMeshPass2): 0 for pass 1;
 * else kPass2 (GS context 2: m_texid[1], ALPHA_2, CLAMP_2), with kPass2Colours when mode 8 reads the colours.
 * @return 1 when queued
 */
int cPCGraphicsMan::addMeshRecord(const unsigned int* words, const sGfxModelMesh* mesh, int c, const t4Matrix& object,
                                  const unsigned char* colours, int uvMode, const t4Matrix* texMat, int pass2)
{
    const sGfxModelContext& ctx = mesh->mContexts[c];
    if (ctx.mNumIndices <= 0)
        return 0;
    unsigned int w[5];
    memcpy(w, words, 4 * sizeof(unsigned int));
    w[2] = (w[2] & ~0x1Fu) | (unsigned int)(scissorIndex() & 0x1F);
    memcpy(&w[4], &m_pCurrentDrawState->m_textureState, sizeof w[4]);
    w[0] = (w[0] & ~0x3C0u) | (3u << 6);
    int view = recordView();
    if (view < 0)
        return 0;
    sGfxRenderState st;
    StateFromDrawState(w, mTexFunc, &st);
    if (sTrackAFailKeep)
        st.mAlphaFail = kGfxAFailKeep;
    if (pass2) {
        // GS context 2 (cPS2DeferManager_writeStateChange; as addCharRecord's environment pass): TEX0_2 = texture 1
        // with its function, ALPHA_2 = word 1 bits 7-11 with FIX_2 = word 0 bits 20-27, CLAMP_2 = word 0 bits 4-5;
        // no frame alpha writes (FRAME_2)
        int tex2 = (short)(w[4] >> 16);
        st.mTexture = (short)(tex2 >= 0 ? tex2 : -1);
        st.mTexFunc = tex2 >= 0 && tex2 < kMaxTextures ? mTexFunc[tex2] : kGfxTfxModulate;
        long long alpha = AlphaRegister((w[1] >> 7) & 0x1F, (w[0] >> 20) & 0xFF);
        if (alpha >= 0) {
            st.mBlendA = (unsigned char)(alpha & 3);
            st.mBlendB = (unsigned char)((alpha >> 2) & 3);
            st.mBlendC = (unsigned char)((alpha >> 4) & 3);
            st.mBlendD = (unsigned char)((alpha >> 6) & 3);
            st.mBlendFix = (unsigned char)(alpha >> 32);
        }
        int clamp = (w[0] >> 4) & 3;
        st.mClampU = clamp == 3 || clamp == 2;
        st.mClampV = clamp == 3 || clamp == 1;
        st.mWriteMask |= kGfxWriteNoAlpha;      // round V2: FRAME_2 FBMSK 0xFF000000 (flipDisplayBuffers)
    }
    st.mPerspective = 1;
    st.mMipmap = 1;
    const int* sc = mViewport.mScissor;
    st.mScissor[0] = (short)sc[0];
    st.mScissor[1] = (short)sc[1];
    st.mScissor[2] = (short)(sc[0] + sc[2] - 1);
    st.mScissor[3] = (short)(sc[1] + sc[3] - 1);
    sGfxRecord* r = GfxDrawListAddRecord(&mList, st, w, viewIndex(screenWorld()));
    if (!r)
        return 0;
    r->mKind = kGfxRecordMesh;
    r->mView = view;
    r->mOwner = mRecordOwner;
    r->mAtEye = mRecordAtEye;
    r->mSource = mesh->mSource;
    r->mId = mesh->mId;
    for (int i = 0; i < 4; i++) {
        const t4Vector& v = object.row[i];
        r->mWorld[i][0] = v.x, r->mWorld[i][1] = v.y, r->mWorld[i][2] = v.z, r->mWorld[i][3] = v.w;
    }
    r->mMeshVertices = mesh->mVertices + ctx.mFirstVertex;
    r->mMeshIndices = mesh->mIndices + ctx.mFirstIndex;
    r->mNumMeshVertices = ctx.mNumVertices;
    r->mNumMeshIndices = ctx.mNumIndices;
    r->mColours = colours;
    r->mColour[0] = r->mColour[1] = r->mColour[2] = r->mColour[3] = 0x80;
    if (uvMode == 2) {
        // VU1.md §5 mode 2: (u, v)' = T0.xy u + T1.xy v + (T2 + T3).xy (qw 10-13: the texture matrix)
        const t4Matrix& t = texMat ? *texMat : t4mat_Identity;
        r->mUvMode = 2;
        r->mUvMatrix[0][0] = t.row[0].x, r->mUvMatrix[0][1] = t.row[0].y;
        r->mUvMatrix[1][0] = t.row[1].x, r->mUvMatrix[1][1] = t.row[1].y;
        r->mUvMatrix[2][0] = t.row[2].x + t.row[3].x, r->mUvMatrix[2][1] = t.row[2].y + t.row[3].y;
    } else if (uvMode == 8) {
        // VU1.md §5 mode 8 / 0x100: (u, v) = T0.xy n.x + T1.xy n.y + T2.xy n.z + T3.xy
        const t4Matrix& t = texMat ? *texMat : t4mat_Identity;
        r->mUvMode = 8;
        for (int k = 0; k < 4; k++)
            r->mUvMatrix[k][0] = t.row[k].x, r->mUvMatrix[k][1] = t.row[k].y;
        r->mUvFromColours = (pass2 & kPass2Colours) != 0;
    }
    mStats.mMeshRecords++;
    mStats.mMeshTriangles += ctx.mNumIndices / 3;
    return 1;
}

/**
 * Round V1: pass 2 of split context @p c (context flags bits 1-2: MODELS.md §2 / §4; VU1.md §5 "Pass 2"), queued
 * right after its pass 1 under the same words @p words, so it lands in the same defer bucket behind it as the PS2's
 * second MSCAL of each batch does. It draws the same vertices with pass 1's colours @p colours (the unclipped pass
 * rewrites only ST; the clipped one takes the third array's colours, the same prelit ones) on GS context 2 (texture
 * m_texid[1], ALPHA_2, CLAMP_2: addMeshRecord), with the pass-2 texgen of @p ctxFlags bits 6-9:
 *   - 0: the UV array as pass 1 left it (a pass-1 mode 2 rewrites it in place);
 *   - 0x100 (model flag 2's reflection): the normal array through the texture matrix @p texMat (the reflection
 *     matrix). The normal array is the batch's third array: the model's normals on a lit instance's chain (RenderModel
 *     sends the model's DMA data), an unlit instance's own colours (V4-5, 0 .. 248 per lane) otherwise; the VU reads
 *     either with ITOF15.
 * Other modes (0x40 / 0x80 / 0x200, no caller seen) and contexts without texture 1 are counted, not drawn.
 * @return 1 when queued
 */
int cPCGraphicsMan::addMeshPass2(const unsigned int* words, const sGfxModelMesh* mesh, int c, const t4Matrix& object,
                                 const unsigned char* colours, int ctxFlags, const t4Matrix* texMat)
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* v = GfxGetEnv("SSX3_GFX_PASS2");
        sOn = !v || *v != '0';
    }
    if (!sOn)
        return 0;
    int mode2 = ctxFlags & 0x3C0;
    if (mode2 != 0 && mode2 != 0x100) {
        mStats.mPass2Other++;
        return 0;
    }
    if (m_pCurrentDrawState->m_textureState.m_texid[1] < 0) {
        mStats.mPass2NoTexture++;
        return 0;
    }
    int uvMode = mode2 == 0x100 ? 8 : ((ctxFlags & 0x1E) == 2 ? 2 : 0);
    int pass2 = kPass2 | (uvMode == 8 && !(ctxFlags & 1) ? kPass2Colours : 0);
    if (!addMeshRecord(words, mesh, c, object, colours, uvMode, texMat, pass2))
        return 0;
    mStats.mPass2Records++;
    mStats.mPass2Reflect += uvMode == 8;
    mStats.mPass2Colours += (pass2 & kPass2Colours) != 0;
    mStats.mPass2Visible += ((words[1] >> 7) & 0x1F) != 3;
    return 1;
}

/**
 * The S1 box record of a RenderModel call (logs, SSX3_GFX_BOXES, the frame file's model lines): sorted as a chain-3
 * record of the current draw state, in layer 7 with Z writes off and depth-sorted for model flag 8, depth-sorted for
 * opacity below 1. It draws nothing itself.
 */
void cPCGraphicsMan::addModelBox(const tInstanceRecord* instance, const t4Matrix& bmat, float opacity, int clip,
                                 int flags)
{
    unsigned int words[5];
    sortWords(3, words);
    words[3] &= 0xC0000000u;
    const tModelRecord* model = instance->m_Model;
    int flag8 = model && (model->unk_010 & 8);
    if (flag8) {
        words[2] = (words[2] & ~0x3E0u) | 0xE0u;            // layer 7
        words[1] = (words[1] & 0xFFBFFFFFu) | 0x400000u;    // Z mask
    }
    if (flag8 || opacity < 1.0f) {
        unsigned int key = (unsigned int)depthKey(bmat.row[3]);
        words[1] = (words[1] & ~3u) | 2u;
        words[2] = (words[2] & 0xE00003FFu) | ((key << 10) & 0x1FFFFC00u);
        words[1] = (words[1] & 0xFE7FFFFFu) | 0x800000u;
        words[1] = (words[1] & 0xFFCFFFFFu) | 0x300000u;
        words[1] = (words[1] & 0xFFF00FFFu) | 0x14000u;
    }
    sGfxRecord* r = addRecord(words);
    if (!r)
        return;
    r->mKind = kGfxRecordModel;
    r->mSource = instance;
    r->mOwner = instance;
    r->mId = instance->m_RID;
    for (int i = 0; i < 4; i++) {
        const t4Vector& v = bmat.row[i];
        r->mWorld[i][0] = v.x, r->mWorld[i][1] = v.y, r->mWorld[i][2] = v.z, r->mWorld[i][3] = v.w;
    }
    for (int e = 0; e < 3; e++)
        r->mMin[e] = instance->m_fvMin.m[e], r->mMax[e] = instance->m_fvMax.m[e];
    r->mClip = clip;
    r->mFlags = flags;
    r->mOpacity = opacity;
}

/** False with SSX3_GFX_RTLIGHTS=0: no real-time light query (the lit instances draw white, as before round S4). */
static bool RtLightsOn()
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* e = GfxGetEnv("SSX3_GFX_RTLIGHTS");
        sOn = !e || *e != '0';
    }
    return sOn != 0;
}

extern float D_004A4440;                         // DrawPatches' shine turn per world unit of camera motion (-0.0005)
extern "C" void fSinCos(float* s, float* c, float angle);      // bx/math3d.cpp: the game's own sine / cosine

namespace {

/**
 * Round V1: cPS2BezierMan::DrawPatches' shine matrix (Render_B370, TERRAIN.md §6) for the camera of view matrix
 * @p view: with c the camera's world position (-(t R^T)), ay = 2 pi frac(c.y k / 2 pi) and ax likewise from c.x
 * (k = D_004A4440), A the rows (1, 0, 0, 0), (0, sin ay, cos ay, 0), (0, -cos ay, sin ay, 0), (0, 0, 0, 1) and B
 * (sin ax, 0, -cos ax, 0), (0, 1, 0, 0), (cos ax, 0, sin ax, 0), (0, 0, 0, 1): shine = B x A x base, base the bias
 * matrix __sti__all_in_one_render_cpp gives cPS2BezierMan_shineBaseMatrix (rows (0.5, 0, 0, 0), (0, -0.5, 0, 0), 0,
 * (0.5, 0.5, 1, 1)). Its x / y columns go to @p out (rows 0-3): the shine pass's uv = (n, 1) x shine.
 */
void ShineMatrix(const t4Matrix& view, float out[4][2])
{
    float cam[3];
    for (int e = 0; e < 3; e++) {
        const float* t = &view.row[3].x;
        const float* r = &view.row[e].x;
        cam[e] = -(t[0] * r[0] + t[1] * r[1] + t[2] * r[2]);
    }
    float ay = cam[1] * D_004A4440 * 0.15915494f, ax = cam[0] * D_004A4440 * 0.15915494f;
    ay = (ay - (float)(int)ay) * 6.2831855f;
    ax = (ax - (float)(int)ax) * 6.2831855f;
    float s1, c1, s2, c2;
    fSinCos(&s1, &c1, ay);
    fSinCos(&s2, &c2, ax);
    t4Matrix a, b, base, rot, shine;
    memset(&a, 0, sizeof a);
    a.row[0].x = 1.0f, a.row[1].y = s1, a.row[1].z = c1, a.row[2].y = -c1, a.row[2].z = s1, a.row[3].w = 1.0f;
    memset(&b, 0, sizeof b);
    b.row[0].x = s2, b.row[0].z = -c2, b.row[1].y = 1.0f, b.row[2].x = c2, b.row[2].z = s2, b.row[3].w = 1.0f;
    memset(&base, 0, sizeof base);
    base.row[0].x = 0.5f, base.row[1].y = -0.5f;
    base.row[3].x = 0.5f, base.row[3].y = 0.5f, base.row[3].z = 1.0f, base.row[3].w = 1.0f;
    MatMul(b, a, &rot);                         // Render_B370's a * b (its operator* applies the right one first)
    MatMul(rot, base, &shine);                  // ... and shineBaseMatrix * rot
    for (int k = 0; k < 4; k++)
        out[k][0] = (&shine.row[k].x)[0], out[k][1] = (&shine.row[k].x)[1];
}

/** xyz of @p v scaled to unit length (the draft's Norm_RM; w 0), or @p v when it is zero. */
t4Vector Normalised3(float x, float y, float z)
{
    t4Vector r;
    float l = __builtin_sqrtf(x * x + y * y + z * z);
    float k = l > 0.0f ? 1.0f / l : 1.0f;
    r.x = x * k, r.y = y * k, r.z = z * k, r.w = 0.0f;
    return r;
}

/**
 * Round V1, model flag 2 (the draft of cPS2GraphicsMan_RenderModel): @p view turned so that the centre of
 * @p instance's box lies straight ahead: with e = -(centre x view), a = |(0, e.y, e.z)| and b = |(e.x, 0, e.z)|, the
 * rotation's rows (b.z, 0, -b.x), (a.y b.x, a.z, a.y b.z), (a.z b.x, -a.y, a.z b.z); the result is view x rotation.
 */
t4Matrix ReflectionView(const t4Matrix& view, const tInstanceRecord* instance)
{
    float c[3];
    for (int k = 0; k < 3; k++)
        c[k] = (instance->m_fvMin.m[k] + instance->m_fvMax.m[k]) * 0.5f;
    t4Vector vc = Apply(view, c[0], c[1], c[2], 1.0f);
    t4Vector a = Normalised3(0.0f, -vc.y, -vc.z);
    t4Vector b = Normalised3(-vc.x, 0.0f, -vc.z);
    t4Matrix rot;
    memset(&rot, 0, sizeof rot);
    rot.row[0].x = b.z, rot.row[0].z = -b.x;
    rot.row[1].x = a.y * b.x, rot.row[1].y = a.z, rot.row[1].z = a.y * b.z;
    rot.row[2].x = a.z * b.x, rot.row[2].y = -a.y, rot.row[2].z = a.z * b.z;
    rot.row[3].w = 1.0f;
    t4Matrix out;
    MatMul(view, rot, &out);
    return out;
}

/**
 * Round V1: the reflection texture matrix of one mesh: (@p world x @p reflView with row 3 = (0, 0, 0, 1)) x
 * D_00504760, the bias matrix __sti__all_in_one_render_cpp builds (rows (0.5, 0, 0, 0), (0, -0.5, 0, 0), 0,
 * (0.5, 0.5, 1, 1)). Through texgen 0x100 a view-space normal n gives (0.5 n.x + 0.5, 0.5 - 0.5 n.y).
 */
t4Matrix ReflectionMatrix(const t4Matrix& world, const t4Matrix& reflView)
{
    t4Matrix vw;
    MatMul(world, reflView, &vw);
    vw.row[3].x = vw.row[3].y = vw.row[3].z = 0.0f, vw.row[3].w = 1.0f;
    t4Matrix bias;
    memset(&bias, 0, sizeof bias);
    bias.row[0].x = 0.5f;
    bias.row[1].y = -0.5f;
    bias.row[3].x = 0.5f, bias.row[3].y = 0.5f, bias.row[3].z = 1.0f, bias.row[3].w = 1.0f;
    t4Matrix out;
    MatMul(vw, bias, &out);
    return out;
}

} // namespace

/**
 * RenderModel (slot 95; cPS2GraphicsMan_RenderModel, the tools/.harness/results_host draft), its control flow with the
 * DMA replaced by draw records (RENDERER3D.md §3.1, MODELS.md §6):
 *   - nothing with the mesh render toggle set or opacity 0; unless @p flags has 0x400 the instance box is clipped
 *     (ClipBoundBox) against the net matrix: outside returns, crossing is retested against the guard band and sets
 *     flags 0x20 unless inside it; an instance flagged 0x4000 is lit (flags 1);
 *   - the object matrix of each hierarchy mesh: @p bmat (DeformMeshMatrix'd for render flag 1), times the mesh's
 *     animation matrix (@p animMats) or the hierarchy's local x parent matrices (translations times the instance
 *     scale), rows 0-2 scaled by the model's vertex scale x the instance scale; flags 0x1020 with several meshes
 *     test each mesh's box;
 *   - per context: its textures, CLAMP from material flags 0x180000, the state from flags 0x660000 (a preset for
 *     caller flag 0x800, else the draft's words on the current draw state; model flag 8: layer 7, additive,
 *     depth-sorted in a pushed state); one record, or below full opacity two (a depth-only pass, then the blend with
 *     FIX = opacity x 128).
 * The current draw state is left as the PS2 leaves it (word 0's program and blend bits, word 1's state, textures).
 * Unlit instances take their own prelit colours (the model cache); real-time lit ones (instance flag 0x4000) the
 * irradiance quadratic of getRealTimeLights' set (litColours, VU1.md §5). Split contexts add pass 2 behind each
 * pass-1 record (round V1, addMeshPass2: texture 1 on GS context 2; model flag 2's reflection matrix and texgen
 * 0x100). The S1 box record stays for the logs.
 */
void cPCGraphicsMan::RenderModel(const tInstanceRecord* instance, const tMaterialBlockRecord* material,
                                 const t4Matrix& bmat, float opacity, const t4Matrix* animMats,
                                 const t4Matrix* texMat, int flags)
{
    GFX_SLOT("RenderModel", "%p, %g, 0x%x", (const void*)instance, opacity, flags);
    mStats.mModelCalls++;
    mFrameHas3D = 1;
    if (cRenderToggles_m_DisableMeshes != 0 || opacity == 0.0f || !instance || PcTracksPickupHidden(instance)) {
        mStats.mModelSkipped++;
        return;
    }
    if (GfxLean()) {
        // a dropped frame (round N0A5): no geometry, but the real-time lights are still asked for. The game's
        // cWorldLightMan::getRealTimeLights advances its light cache (LightCacheArray: an LRU of 32 entries), which
        // later drawn frames read; skipping it left the cache, and so the lit instances' colours, unlike the first run
        mStats.mModelSkipped++;
        if (!(instance->m_iFlags & 0x4000) || !instance->m_Model || !material || !RtLightsOn())
            return;
        updateMatrices();
        t4Vector lo, hi;
        lo.x = instance->m_fvMin.m[0], lo.y = instance->m_fvMin.m[1], lo.z = instance->m_fvMin.m[2], lo.w = 1.0f;
        hi.x = instance->m_fvMax.m[0], hi.y = instance->m_fvMax.m[1], hi.z = instance->m_fvMax.m[2], hi.w = 1.0f;
        if ((flags & 0x400) || ClipBoundBox(lo, hi, mNetMatrix) != GM_CLIPCODE_OUTSIDE)
            getRealTimeLights((tInstanceRecord*)instance);
        return;
    }
    quadTest(instance);
    mRecordOwner = instance;            // round F1: the mesh records' owner (framepace.cpp matches them by it)
    // round J1: flags 0x5420 are cSkyBox::render's alone (the sky, at the camera's position): its meshes are composed
    // at the view's eye (GfxAtEyeClip). Round FP2: at every fps (it was fps not native only): at native the float
    // product moved the sky by up to 0.6 PS2 pixels at random from one tick to the next, most in the air
    mRecordAtEye = flags == 0x5420;
    updateMatrices();
    t4Vector lo, hi;
    lo.x = instance->m_fvMin.m[0], lo.y = instance->m_fvMin.m[1], lo.z = instance->m_fvMin.m[2], lo.w = 1.0f;
    hi.x = instance->m_fvMax.m[0], hi.y = instance->m_fvMax.m[1], hi.z = instance->m_fvMax.m[2], hi.w = 1.0f;
    int clip = GM_CLIPCODE_INSIDE;
    if (!(flags & 0x400)) {
        clip = ClipBoundBox(lo, hi, mNetMatrix);
        if (clip == GM_CLIPCODE_OUTSIDE) {
            mStats.mModelOutside++;
            return;
        }
        if (clip == GM_CLIPCODE_CROSSING && ClipBoundBox(lo, hi, mGuardBandMatrix) != GM_CLIPCODE_INSIDE)
            flags |= 0x20;
    }
    if (clip == GM_CLIPCODE_CROSSING)
        mStats.mModelCrossing++, mStats.mModelGuard += (flags & 0x20) != 0;
    else
        mStats.mModelInside++;
    addModelBox(instance, bmat, opacity, clip, flags);
    const tModelRecord* model = instance->m_Model;
    if (!model || !material)
        return;
    const t4Vector* lights = 0;
    if (instance->m_iFlags & 0x4000) {
        flags |= 1;
        mStats.mModelLit++;
        const cIrradiance* rt = RtLightsOn() ? getRealTimeLights((tInstanceRecord*)instance) : 0;
        lights = rt ? rt->mVectors : 0;
    }
    cPCModelCache& cache = cPCModelCache::Get();
    const sGfxModelMesh* mesh = cache.Mesh(model);
    if (!mesh || mesh->mNumMeshes != model->m_iNumMeshes) {
        mStats.mModelNoMesh++;
        return;
    }
    const sGfxInstanceColours* colours = cache.Colours(instance, mesh);
    const unsigned char* rgba = colours ? colours->mRgba : 0;
    if (!rgba)
        mStats.mModelNoColours++;

    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0xC0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    float s = instance->m_fScale;
    float vs[3];
    memcpy(vs, model->unk_018, sizeof vs);
    t4Vector scale;
    scale.x = vs[0] * s, scale.y = vs[1] * s, scale.z = vs[2] * s, scale.w = 1.0f;
    t4Matrix base = bmat;
    if (instance->m_sRenderFlags & 1)
        DeformMeshMatrix(base);
    t4Matrix object = ScaleRows(base, scale);
    const tMeshHeirarchyRecord* hier = model->m_MeshHeirarchy;
    int numMeshes = model->m_iNumMeshes;
    enum { kMaxBones = 64 };                    // the PS2's scratchpad holds 24
    t4Matrix bones[kMaxBones];
    const t4Matrix* mats = animMats;
    if (!mats && (numMeshes > 1 || (const void*)hier[0].m_pMeshMatrix != (const void*)&t4mat_Identity)) {
        if (numMeshes > kMaxBones) {
            mStats.mModelNoMesh++;
            return;
        }
        for (int i = 0; i < numMeshes; i++) {
            t4Matrix local = *(const t4Matrix*)hier[i].m_pMeshMatrix;
            local.row[3].x *= s, local.row[3].y *= s, local.row[3].z *= s;
            if (hier[i].m_iParentID != -1 && hier[i].m_iParentID < i)
                MatMul(local, bones[hier[i].m_iParentID], &bones[i]);
            else
                bones[i] = local;
        }
        mats = bones;
    }
    int flag8 = (model->unk_010 & 8) != 0;
    if (flag8) {
        ds[1] = ds[0];
        m_pCurrentDrawState = ++ds;
        ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | 0xE0u;
        ds->m_bitGroups[1] = (ds->m_bitGroups[1] & 0xFFBFFFFFu) | 0x400000u;
    }
    // model flag 2 (round V1; the draft's reflMat): the view turned to face the instance's box centre, then per mesh
    // T = (world x view, translation cleared) x D_00504760 (rows (.5, 0, 0, 0), (0, -.5, 0, 0), 0, (.5, .5, 1, 1)):
    // pass 2's normal array -> UV (texgen 0x100) and pass 1's texture matrix for the reflection materials
    const int reflect = (model->unk_010 & 2) != 0;
    t4Matrix reflView, refl;
    if (reflect)
        reflView = ReflectionView(*GetView(), instance);
    material = PcTracksCrowdMaterial(instance, material);   // a crowd's animated cells (pc/tracks/crowds.cpp)
    material = PcTracksMovieMaterial(instance, material);   // a jumbotron screen's video (pc/tracks/screens.cpp)
    if (const sGfxModelMesh* flag = PcTracksFlagMesh(instance, mesh, &object, &rgba)) {
        mesh = flag;                                        // a waving flag's grid (pc/tracks/screens.cpp)
        mats = 0;
    }
    sRmMaterial* const* matList = (sRmMaterial* const*)((const char*)material + 4);
    for (int i = 0; i < numMeshes; i++) {
        const tMeshRecord* m = hier[i].m_Mesh;
        if (!m || m->m_iNumContexts == 0)
            continue;
        t4Matrix world = base;
        if (mats) {
            MatMul(mats[i], base, &world);
            object = ScaleRows(world, scale);
        }
        if (reflect)
            refl = ReflectionMatrix(world, reflView);
        if (numMeshes > 1 && (flags & 0x1020) == 0x1020) {
            t4Matrix clipMat;
            MatMul(world, mNetMatrix, &clipMat);
            t4Vector mlo, mhi;
            mlo.x = m->m_fvMin.m[0], mlo.y = m->m_fvMin.m[1], mlo.z = m->m_fvMin.m[2], mlo.w = 1.0f;
            mhi.x = m->m_fvMax.m[0], mhi.y = m->m_fvMax.m[1], mhi.z = m->m_fvMax.m[2], mhi.w = 1.0f;
            if (ClipBoundBox(mlo, mhi, clipMat) == GM_CLIPCODE_OUTSIDE)
                continue;
        }
        int first = mesh->mFirstContext[i];
        for (int j = 0; j < m->m_iNumContexts && first + j < mesh->mFirstContext[i + 1]; j++) {
            const sRmContext* ctx = ((const sRmContext* const*)m->m_pContexts)[j];
            const sRmMaterial* mat = matList[ctx->mMaterial];
            unsigned int mflags = mat->mFlags;
            if (ctx->mFlags & 8)
                mflags |= 0x40000;
            ds->m_textureState.m_texid[0] = mat->mTex0;
            ds->m_textureState.m_texid[1] = mat->mTex1;
            unsigned int* w = ds->m_bitGroups;
            int ctxFlags = flags;
            const t4Matrix* ctxTex = texMat;
            int preset = -1;
            if (cRenderToggles_m_DisableMeshReflection != 0)
                mflags &= ~0x600000u;
            int usePreset = (flags >> 11) & 1;
            switch (mflags & 0x180000) {
            case 0x80000:
                usePreset = 0;
                SetW(&w[0], ~0xC, 8);
                break;
            case 0x100000:
                usePreset = 0;
                SetW(&w[0], ~0xC, 4);
                break;
            case 0x180000:
                usePreset = 0;
                SetW(&w[0], ~0xC, 0xC);
                break;
            default:
                SetW(&w[0], ~0xC, 0);
                break;
            }
            if (flag8) {
                SetW(&w[1], ~0x7C, 0x1C);
                SetW(&w[1], ~0xF80, 0x180);
                setDepth(depthKey(object.row[3]));
                SetW(&w[1], (int)0xFE7FFFFF, 0x800000);
                SetW(&w[1], (int)0xFFCFFFFF, 0x300000);
                SetW(&w[1], (int)0xFFF00FFF, 0x14000);
            } else {
                switch (mflags & 0x660000) {
                case 0x0:
                    if (usePreset) {
                        preset = 0;
                    } else {
                        SetW(&w[1], ~0x7C, 4);
                        SetW(&w[1], ~0xF80, 0x180);
                        SetW(&w[1], ~3, 0);
                        SetW(&w[2], (int)0xE00003FF, 0);
                        SetW(&w[1], (int)0xFE7FFFFF, 0x800000);
                        SetW(&w[1], (int)0xFFCFFFFF, 0);
                        SetW(&w[1], (int)0xFFF00FFF, 0x14000);
                    }
                    break;
                case 0x20000:
                    if (usePreset) {
                        preset = 2;
                    } else {
                        SetW(&w[1], ~0x7C, 0x14);
                        SetW(&w[1], ~0xF80, 0x180);
                        SetW(&w[1], ~3, 1);
                        SetW(&w[2], (int)0xE00003FF, 0);
                        SetW(&w[1], (int)0xFE7FFFFF, 0x800000);
                        SetW(&w[1], (int)0xFFCFFFFF, 0x300000);
                        SetW(&w[1], (int)0xFFF00FFF, 0x5C000);
                    }
                    break;
                case 0x40000:
                case 0x60000:
                    SetW(&w[1], ~0x7C, 0x14);
                    SetW(&w[1], ~0xF80, 0x180);
                    setDepth(depthKey(object.row[3]));
                    SetW(&w[1], (int)0xFE7FFFFF, 0x800000);
                    SetW(&w[1], (int)0xFFCFFFFF, 0x300000);
                    SetW(&w[1], (int)0xFFF00FFF, 0x14000);
                    break;
                case 0x200000:
                case 0x600000:
                    if (usePreset) {
                        preset = (mflags & 0x660000) == 0x200000 ? 1 : 0;
                    } else {
                        SetW(&w[1], ~0x7C, 4);
                        SetW(&w[1], ~0xF80, (mflags & 0x660000) == 0x200000 ? 0x100 : 0x880);
                        SetW(&w[1], ~3, 0);
                        SetW(&w[2], (int)0xE00003FF, 0);
                        SetW(&w[1], (int)0xFE7FFFFF, 0x800000);
                        SetW(&w[1], (int)0xFFCFFFFF, (mflags & 0x660000) == 0x200000 ? 0x300000 : 0);
                        SetW(&w[1], (int)0xFFF00FFF, 0x14000);
                    }
                    ctxFlags = flags | (reflect ? 0x100 : 0);
                    ctxTex = reflect ? &refl : texMat;
                    break;
                default:                        // 0x220000 / 0x260000 / 0x620000 / 0x660000 and the rest
                    SetW(&w[1], ~0x7C, 0x14);
                    {
                        unsigned int v = mflags & 0x660000;
                        SetW(&w[1], ~0xF80, v == 0x620000 || v == 0x660000 ? 0x880
                                                : (v == 0x220000 || v == 0x260000 ? 0x100 : 0x180));
                    }
                    setDepth(depthKey(object.row[3]));
                    SetW(&w[1], (int)0xFE7FFFFF, 0x800000);
                    SetW(&w[1], (int)0xFFCFFFFF, 0x300000);
                    SetW(&w[1], (int)0xFFF00FFF, 0x14000);
                    ctxFlags = flags | (reflect ? 0x100 : 0);
                    ctxTex = reflect ? &refl : texMat;
                    break;
                }
            }
            // pass-1 texgen: flags bits 1-4 (VU1.md §5); mode 2 (the UV matrix) only, the caller's texMat
            int uvMode = ctxFlags & 0x1E;
            if (uvMode && uvMode != 2)
                mStats.mTexgenOther++;
            const unsigned char* col;
            if (ctxFlags & 1)
                col = litColours(mesh, first + j, world, lights);
            else
                col = rgba ? rgba + 4 * mesh->mContexts[first + j].mFirstVertex : 0;
            const int split = (mesh->mContexts[first + j].mFlags & 6) != 0;
            // round T5F13: an imported track's sorted translucent context (Tricky's list 2, TRICKY.md 35.5) takes the
            // alpha over which it writes depth from setting track_translucency (pc/tracks/look.cpp), in a copy of the
            // words (the current state's AREF stays SSX 3's)
            unsigned int trackWords[4];
            const unsigned int* ownWords = w;
            int trackAref = 0, trackKeep = 0;
            if (opacity == 1.0f && preset < 0 && !flag8 && (mflags & 0x40000) &&
                PcTracksTranslucentState(&trackAref, &trackKeep)) {
                memcpy(trackWords, w, sizeof trackWords);
                SetW(&trackWords[1], (int)0xFFF00FFF, (trackAref & 0xFF) << 12);
                ownWords = trackWords;
                sTrackAFailKeep = trackKeep;
            }
            if (opacity == 1.0f) {
                const unsigned int* pw = preset >= 0 ? presetWords(preset) : ownWords;
                if (addMeshRecord(pw, mesh, first + j, object, col, uvMode, ctxTex) && split)
                    addMeshPass2(pw, mesh, first + j, object, col, ctxFlags, ctxTex);
                sTrackAFailKeep = 0;
            } else {
                // translucent: a depth pass in a pushed state, then the blended pass with the opacity as FIX
                ds[1] = ds[0];
                m_pCurrentDrawState = ds + 1;
                unsigned int* p = ds[1].m_bitGroups;
                setDepth(depthKey(object.row[3]));
                SetW(&p[1], ~0x7C, 0xC);
                SetW(&p[1], ~0xF80, 0x180);
                if (addMeshRecord(p, mesh, first + j, object, col, uvMode, ctxTex) && split)
                    addMeshPass2(p, mesh, first + j, object, col, ctxFlags, ctxTex);
                ds[1] = ds[0];
                SetW(&p[1], (int)0xFE7FFFFF, 0x800000);
                p[1] &= 0xFFCFFFFFu;
                SetW(&p[1], (int)0xFFF00FFF, 0x14000);
                SetW(&p[0], (int)0xFFF00FFF, ((int)(opacity * 128.0f) & 0xFF) << 12);
                SetW(&p[1], ~0x7C, 0x2C);
                if (addMeshRecord(p, mesh, first + j, object, col, uvMode, ctxTex) && split)
                    addMeshPass2(p, mesh, first + j, object, col, ctxFlags, ctxTex);
                m_pCurrentDrawState = ds;
            }
        }
    }
    if (flag8)
        m_pCurrentDrawState = ds - 1;
}

// ---- the irradiance quadratic and characters (round S4) ------------------------------------------------------------

namespace {

/**
 * The VU1 programs' lighting (chain 3 lit models, VU1.md §5; chain 6, §6): with m the vertex normal through the
 * normal rows (not renormalised) and L the ten light vectors already scaled (x128 / x255), each lane of
 * L0 + L1 m.x² + L2 m.y² + L3 m.z² + L4 m.x m.y + L5 m.z m.x + L6 m.y m.z + L7 m.x + L8 m.y + L9 m.z in the
 * programs' accumulation order, clamped to 0 .. 255 and truncated (MAX / MINI I, FTOI0) into @p out (R, G, B, A).
 */
void Quadratic(const t4Vector* l, float mx, float my, float mz, unsigned char* out)
{
    float sx = mx * mx, sy = my * my, sz = mz * mz;
    float yz = my * mz, zx = mz * mx, xy = mx * my;
    for (int c = 0; c < 4; c++) {
        float v = (&l[0].x)[c];
        v += (&l[1].x)[c] * sx;
        v += (&l[2].x)[c] * sy;
        v += (&l[3].x)[c] * sz;
        v += (&l[4].x)[c] * xy;
        v += (&l[5].x)[c] * zx;
        v += (&l[6].x)[c] * yz;
        v += (&l[7].x)[c] * mx;
        v += (&l[8].x)[c] * my;
        v += (&l[9].x)[c] * mz;
        v = v > 0.0f ? v : 0.0f;
        v = v < 255.0f ? v : 255.0f;
        out[c] = (unsigned char)(int)v;
    }
}

/** Sets the @p width-bit field at @p shift of draw-state word @p w to @p v (DrawCharModel's SetField). */
void SetField(unsigned int* w, int shift, int width, int v)
{
    unsigned int mask = ((1u << width) - 1u) << shift;
    *w = (*w & ~mask) | (((unsigned int)v << shift) & mask);
}

/** A 32-bit word of game data at @p p + @p off. */
unsigned int Rd32(const void* p, int off)
{
    unsigned int v;
    memcpy(&v, (const char*)p + off, 4);
    return v;
}

/** A 16-bit word of game data at @p p + @p off. */
short Rd16(const void* p, int off)
{
    short v;
    memcpy(&v, (const char*)p + off, 2);
    return v;
}

} // namespace

/**
 * A real-time lit context's vertex colours (chain 3, flags bit 0; VU1.md §5): the light set @p lights (cIrradiance,
 * ten vectors, uploaded as is) with x, y, z x 128 and w 128 for L0 / 0 for the rest, as the pass-1 setup scales them;
 * the normal through the rows of @p normalMatrix (RenderModel's unscaled mesh matrix, TOPS+9..11). @return 4 bytes per
 * vertex of context @p c in the frame arena, or 0 (white) without lights
 */
const unsigned char* cPCGraphicsMan::litColours(const sGfxModelMesh* mesh, int c, const t4Matrix& normalMatrix,
                                                const t4Vector* lights)
{
    const sGfxModelContext& ctx = mesh->mContexts[c];
    if (!lights || ctx.mNumVertices <= 0)
        return 0;
    unsigned char* out = (unsigned char*)GfxFrameAlloc(4 * ctx.mNumVertices);
    if (!out)
        return 0;
    t4Vector l[10];
    for (int i = 0; i < 10; i++) {
        l[i].x = lights[i].x * 128.0f, l[i].y = lights[i].y * 128.0f, l[i].z = lights[i].z * 128.0f;
        l[i].w = i == 0 ? 128.0f : 0.0f;
    }
    const t4Vector& n0 = normalMatrix.row[0];
    const t4Vector& n1 = normalMatrix.row[1];
    const t4Vector& n2 = normalMatrix.row[2];
    const sGfxModelVertex* v = mesh->mVertices + ctx.mFirstVertex;
    for (int i = 0; i < ctx.mNumVertices; i++) {
        float mx = n0.x * v[i].mNx + n1.x * v[i].mNy + n2.x * v[i].mNz;
        float my = n0.y * v[i].mNx + n1.y * v[i].mNy + n2.y * v[i].mNz;
        float mz = n0.z * v[i].mNx + n1.z * v[i].mNy + n2.z * v[i].mNz;
        Quadratic(l, mx, my, mz, out + 4 * i);
    }
    return out;
}

/**
 * Queues chunk @p chunk of the character part @p mesh as one record in the current view and draw state (program 6,
 * the chunk's textures): the main pass (@p envPass 0: context 1, the chunk's triangles) or the environment pass (1:
 * context 2, VU1.md §6 program 0xB58: the spec texture m_texid[1], ALPHA_2 from word 1 bits 7-11 with FIX from word
 * 0 bits 20-27, CLAMP_2 from word 0 bits 4-5, the same tests, no frame alpha writes (round V2: FRAME_2 FBMSK); the
 * batches the chain re-draws). @p vertices / @p
 * colours: the part's skinned vertices (world space) and lit colours. @return 1 when queued
 */
int cPCGraphicsMan::addCharRecord(const sGfxCharMesh* mesh, int chunk, int envPass, const sGfxModelVertex* vertices,
                                  const unsigned char* colours)
{
    const sGfxCharChunk& ch = mesh->mChunks[chunk];
    int numIndices = envPass ? ch.mNumEnvIndices : ch.mNumIndices;
    if (numIndices <= 0 || ch.mNumVertices <= 0)
        return 0;
    unsigned int w[5];
    sDrawState* ds = m_pCurrentDrawState;
    memcpy(w, ds->m_bitGroups, 4 * sizeof(unsigned int));
    w[2] = (w[2] & ~0x1Fu) | (unsigned int)(scissorIndex() & 0x1F);
    memcpy(&w[4], &ds->m_textureState, sizeof w[4]);
    int view = recordView();
    if (view < 0)
        return 0;
    sGfxRenderState st;
    StateFromDrawState(w, mTexFunc, &st);
    if (envPass) {
        int tex2 = (short)(w[4] >> 16);
        st.mTexture = (short)(tex2 >= 0 ? tex2 : -1);
        st.mTexFunc = tex2 >= 0 && tex2 < kMaxTextures ? mTexFunc[tex2] : kGfxTfxModulate;
        long long alpha = AlphaRegister((w[1] >> 7) & 0x1F, (w[0] >> 20) & 0xFF);
        if (alpha >= 0) {
            st.mBlendA = (unsigned char)(alpha & 3);
            st.mBlendB = (unsigned char)((alpha >> 2) & 3);
            st.mBlendC = (unsigned char)((alpha >> 4) & 3);
            st.mBlendD = (unsigned char)((alpha >> 6) & 3);
            st.mBlendFix = (unsigned char)(alpha >> 32);
        }
        int clamp = (w[0] >> 4) & 3;
        st.mClampU = clamp == 3 || clamp == 2;
        st.mClampV = clamp == 3 || clamp == 1;
        st.mWriteMask |= kGfxWriteNoAlpha;      // round V2: FRAME_2 FBMSK 0xFF000000 (flipDisplayBuffers)
    }
    if (sCharGhost < 1.0f) {
        // round OM1b: a Jam's ghost (MODES_ONLINE section 11): the main pass blended by FIX, Cs x ghost + Cd x (1 -
        // ghost) (GS ALPHA A Cs, B Cd, C FIX, D Cd); the environment pass's FIX scaled the same, or left out when its
        // blend does not go through FIX. The depth test and write stay the chunk's.
        const int fix = (int)(sCharGhost * 128.0f + 0.5f);
        if (envPass) {
            if (st.mBlendC != 2)
                return 0;
            st.mBlendFix = (unsigned char)(st.mBlendFix * fix / 128);
        } else {
            st.mBlend = 1;
            st.mBlendA = 0, st.mBlendB = 1, st.mBlendC = 2, st.mBlendD = 1;
            st.mBlendFix = (unsigned char)fix;
        }
    }
    st.mPerspective = 1;
    st.mMipmap = 1;
    const int* sc = mViewport.mScissor;
    st.mScissor[0] = (short)sc[0];
    st.mScissor[1] = (short)sc[1];
    st.mScissor[2] = (short)(sc[0] + sc[2] - 1);
    st.mScissor[3] = (short)(sc[1] + sc[3] - 1);
    sGfxRecord* r = GfxDrawListAddRecord(&mList, st, w, viewIndex(screenWorld()));
    if (!r)
        return 0;
    r->mKind = kGfxRecordMesh;
    r->mView = view;
    r->mOwner = mRecordOwner;
    r->mSource = mesh->mHeader;
    r->mId = (unsigned int)chunk;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r->mWorld[i][j] = i == j ? 1.0f : 0.0f;
    r->mMeshVertices = vertices + ch.mFirstVertex;
    r->mMeshIndices = mesh->mIndices + (envPass ? ch.mFirstEnvIndex : ch.mFirstIndex);
    r->mNumMeshVertices = ch.mNumVertices;
    r->mNumMeshIndices = numIndices;
    r->mColours = colours + 4 * ch.mFirstVertex;
    r->mColour[0] = r->mColour[1] = r->mColour[2] = r->mColour[3] = 0x80;
    r->mCharPass = envPass ? 2 : 1;
    if (envPass) {
        mStats.mCharEnvRecords++;
    } else {
        mStats.mCharRecords++;
        mStats.mCharTriangles += numIndices / 3;
    }
    return 1;
}

/**
 * SSX3_CHAR_LIGHT_DUMP=path (SSX3_CHAR_LIGHT_DUMP_SKIP=k: after k DrawCharModel calls): the lighting check's input,
 * text, for 64 calls: per call the ten scaled light vectors @p l and the camera, then per vertex (every 7th) its bind
 * normal, its normal bone's palette rows 0-2, and what the host made of it (world normal, @p colours, @p env UV).
 */
void cPCGraphicsMan::charLightDump(const sGfxCharMesh* mesh, const t4Vector* l, const sGfxModelVertex* skinned,
                                   const unsigned char* colours, const sGfxModelVertex* env)
{
    static int sState = -1, sCalls, sSkip;
    static FILE* sFile;
    if (sState < 0) {
        const char* path = GfxGetEnv("SSX3_CHAR_LIGHT_DUMP");
        const char* skip = GfxGetEnv("SSX3_CHAR_LIGHT_DUMP_SKIP");
        sSkip = 0;
        for (const char* c = skip; c && *c >= '0' && *c <= '9'; c++)
            sSkip = sSkip * 10 + (*c - '0');
        sFile = path ? fopen(path, "w") : 0;
        sState = sFile ? 1 : 0;
    }
    if (!sState || sCalls++ < sSkip)
        return;
    if (sCalls > sSkip + 64) {
        fclose(sFile);
        sState = 0;
        return;
    }
    fprintf(sFile, "call %.16s\nlights", (const char*)mesh->mHeader);
    for (int i = 0; i < 10; i++)
        fprintf(sFile, " %a %a %a %a", l[i].x, l[i].y, l[i].z, l[i].w);
    const t4Matrix& cam = mViewStack[mViewDepth];
    fprintf(sFile, "\ncamera");
    for (int i = 0; i < 16; i++)
        fprintf(sFile, " %a", (&cam.row[0].x)[i]);
    fprintf(sFile, "\n");
    for (int i = 0; i < mesh->mNumVertices; i += 7) {
        const sGfxCharVertex& v = mesh->mVertices[i];
        const t4Matrix& r = mPalette[v.mNormalBone < kMaxPalette ? v.mNormalBone : 0];
        fprintf(sFile, "v %a %a %a", v.mNx, v.mNy, v.mNz);
        for (int k = 0; k < 3; k++)
            fprintf(sFile, " %a %a %a %a", r.row[k].x, r.row[k].y, r.row[k].z, r.row[k].w);
        fprintf(sFile, " %a %a %a %d %d %d %d %a %a\n", skinned[i].mNx, skinned[i].mNy, skinned[i].mNz,
                colours[4 * i], colours[4 * i + 1], colours[4 * i + 2], colours[4 * i + 3], env[i].mU, env[i].mV);
    }
    fflush(sFile);
}

/** ResolveCharModel: the PS2 renderer's relocation (cNullGraphicsMan), then the part's conversion (charcache.h). */
void cPCGraphicsMan::ResolveCharModel(tMdfModelHeader* inModel, char* modelData, int* partBoneOffset,
                                      int& numBlendedMats, tMdfBlendedMatrix* blendedMats, float* morphWeights)
{
    cNullGraphicsMan::ResolveCharModel(inModel, modelData, partBoneOffset, numBlendedMats, blendedMats,
                                       morphWeights);
    if (inModel && GfxCharsEnabled())
        cPCCharCache::Get().Resolved(inModel, modelData);
}

/** PurgeCharModel (a cAnimModel is destroyed): its parts' meshes are freed at the end of the frame. */
void cPCGraphicsMan::PurgeCharModel(tMdfModelHeader* model)
{
    cNullGraphicsMan::PurgeCharModel(model);
    if (model)
        cPCCharCache::Get().Purged(model);
}

/** PurgeCharModels (cGame::purge): every converted part retires. */
void cPCGraphicsMan::PurgeCharModels()
{
    cNullGraphicsMan::PurgeCharModels();
    cPCCharCache::Get().PurgedAll();
}

/**
 * DrawCharModel (slot 99; cPS2GraphicsMan_DrawCharModel, render/ps2graphicsman.cpp, matched C): its draw-state edits
 * on a
 * pushed state (InitCharMatrices' program 6 and word 3, the spec texture of the first chunk's env slot as m_texid[1],
 * CLAMP_2, the depth key from the first blended matrix; per chunk TFX HIGHLIGHT2, its texture, the opaque or
 * alpha-blended state, or @p additive's) with the VU1 work done here (VU1.md §6): every vertex of the part skinned on
 * the CPU by its blended matrix from GenerateBlendedMatrices (position B p, normal m = R n with R the same matrix's
 * rows 0-2, before the camera), lit by the irradiance quadratic with SetIrradiance's ten vectors x 255 in all four
 * lanes (0x1150), and given the environment pass's UV ((m E).xy + 0.5, E rows 0-2 of the camera x the texture-bias
 * matrix: writeVu1ProgramSetup type 6). Each drawn chunk becomes a record, plus one for its environment batches
 * unless ALPHA_2 leaves the frame as it is (mode 3: the specular toggle). @p scale and @p cheatCharId are unused, as
 * on the PS2. The skinning is on the CPU so both back ends draw the same vertices through the model path. Round Q1:
 * the morph chunks' positions get their weighted targets first (GfxCharMorph: the morph program, chunk flag 0x100).
 */
void cPCGraphicsMan::DrawCharModel(const tMdfModelHeader* header, const char* data, float scale, int additive,
                                   int cheatCharId)
{
    GFX_SLOT("DrawCharModel", "%p, %d", (const void*)header, additive);
    (void)scale, (void)cheatCharId;
    double t0 = mStatsEvery ? GfxNowMs() : 0.0;
    mStats.mCharCalls++;
    mFrameHas3D = 1;
    if (cRenderToggles_m_DisablePlayerStrips != 0 || !header || !data || !GfxCharsEnabled() || GfxLean())
        return;
    mRecordOwner = data;                // round F1: the character records' owner (one rider's model data)
    {
        const t4Matrix* view = GetView();   // round OM1b: the camera's world position (-(t R^T)), for the fade
        float cam[3] = {0.0f, 0.0f, 0.0f};
        for (int e = 0; view && e < 3; e++)
            cam[e] = -(view->row[3].x * view->row[e].x + view->row[3].y * view->row[e].y
                       + view->row[3].z * view->row[e].z);
        sCharGhost = PcNetFormatGhostAlpha(cam);
    }
    sDrawState* ds = m_pCurrentDrawState;
    ds[1] = ds[0];
    m_pCurrentDrawState = ++ds;
    unsigned int* w = ds->m_bitGroups;
    // InitCharMatrices: program 6; word 3 the lighting packet's address (a per-call stamp: the PS2's differ per call)
    SetField(&w[0], 6, 4, 6);
    w[3] = (w[3] & 0xC0000000u) | (++mCharStamp & 0x3FFFFFFFu);
    updateMatrices();
    const unsigned char* chunks = (const unsigned char*)data + Rd32(header, 0x20);
    int numChunks = Rd16(header, 0x48);
    const t4Matrix* bones = mPalette;
    int envSlot = Rd16(chunks, 8);
    ds->m_textureState.m_texid[1] = (short)(envSlot >= 0 && envSlot < 10 ? mCharSpecTexID[envSlot] : -1);
    SetField(&w[0], 4, 2, 3);
    int z = depthKey(bones[0].row[3]) + 0x10;
    z = z < 0x400 ? z : 0x400;
    int specular = cRenderToggles_m_DisableCharacterSpecular == 0 ? 0x11 : 3;
    if (additive) {
        SetField(&w[0], 20, 8, 0);
        SetField(&w[1], 2, 5, 7);
        SetField(&w[1], 7, 5, specular);
        SetField(&w[1], 0, 2, 2);
        SetField(&w[2], 10, 19, z);
        SetField(&w[1], 23, 2, 1);
        SetField(&w[1], 20, 2, 0);
        SetField(&w[1], 12, 8, 20);
    }
    const sGfxCharMesh* mesh = cPCCharCache::Get().Mesh(header, data);
    sGfxModelVertex* skinned = 0;
    sGfxModelVertex* envSkinned = 0;
    unsigned char* colours = 0;
    if (mesh && mesh->mNumVertices > 0) {
        int n = mesh->mNumVertices;
        skinned = (sGfxModelVertex*)GfxFrameAlloc(n * (int)sizeof(sGfxModelVertex));
        envSkinned = (sGfxModelVertex*)GfxFrameAlloc(n * (int)sizeof(sGfxModelVertex));
        colours = (unsigned char*)GfxFrameAlloc(4 * n);
    }
    if (skinned && envSkinned && colours) {
        if (mesh->mMaxPalette > mPaletteSize)
            mStats.mCharShortPalette++;
        t4Vector l[10];
        for (int i = 0; i < 10; i++) {
            const t4Vector& v = mIrradiance.mVectors[i];
            l[i].x = v.x * 255.0f, l[i].y = v.y * 255.0f, l[i].z = v.z * 255.0f, l[i].w = v.w * 255.0f;
        }
        // E: rows 0-2 of (camera x bias), the bias (0.5, -0.5) scale + (0.5, 0.5, 1, 1) row 3 (writeVu1ProgramSetup)
        const t4Matrix& cam = mViewStack[mViewDepth];
        float e[3][2];
        for (int i = 0; i < 3; i++) {
            const t4Vector& v = cam.row[i];
            e[i][0] = 0.5f * v.x + 0.5f * v.w;
            e[i][1] = -0.5f * v.y + 0.5f * v.w;
        }
        const sGfxCharVertex* src = mesh->mVertices;
        const float* morphed = GfxCharMorph(mesh, header);     // round Q1: faces, finger poses (morph chunks)
        for (int i = 0; i < mesh->mNumVertices; i++) {
            const sGfxCharVertex& s = src[i];
            const float* p = morphed ? morphed + 3 * i : &s.mX;
            const t4Matrix& b = bones[s.mBone < kMaxPalette ? s.mBone : 0];
            const t4Matrix& r = bones[s.mNormalBone < kMaxPalette ? s.mNormalBone : 0];
            sGfxModelVertex& o = skinned[i];
            o.mX = b.row[0].x * p[0] + b.row[1].x * p[1] + b.row[2].x * p[2] + b.row[3].x;
            o.mY = b.row[0].y * p[0] + b.row[1].y * p[1] + b.row[2].y * p[2] + b.row[3].y;
            o.mZ = b.row[0].z * p[0] + b.row[1].z * p[1] + b.row[2].z * p[2] + b.row[3].z;
            o.mNx = r.row[0].x * s.mNx + r.row[1].x * s.mNy + r.row[2].x * s.mNz;
            o.mNy = r.row[0].y * s.mNx + r.row[1].y * s.mNy + r.row[2].y * s.mNz;
            o.mNz = r.row[0].z * s.mNx + r.row[1].z * s.mNy + r.row[2].z * s.mNz;
            o.mU = s.mU, o.mV = s.mV;
            Quadratic(l, o.mNx, o.mNy, o.mNz, colours + 4 * i);
            envSkinned[i] = o;
            envSkinned[i].mU = o.mNx * e[0][0] + o.mNy * e[1][0] + o.mNz * e[2][0] + 0.5f;
            envSkinned[i].mV = o.mNx * e[0][1] + o.mNy * e[1][1] + o.mNz * e[2][1] + 0.5f;
        }
        mStats.mCharVertices += mesh->mNumVertices;
        charLightDump(mesh, l, skinned, colours, envSkinned);
    } else {
        mStats.mCharNoMesh++;
        mesh = 0;
    }
    for (int c = 0; c < numChunks; c++) {
        const unsigned char* chunk = chunks + 0x14 * c;
        unsigned int flags = Rd32(chunk, 0);
        int tex = (int)Rd32(chunk, 4);
        SetTextureFunction(tex, kGfxTfxHighlight2);
        ds->m_textureState.m_texid[0] = (short)tex;
        if (!additive) {
            if (flags & 0x8000) {
                SetField(&w[1], 2, 5, 5);
                SetField(&w[0], 20, 8, (unsigned char)Rd16(chunk, 0xA));
                SetField(&w[1], 7, 5, 0xC);
                SetField(&w[1], 0, 2, 2);
                SetField(&w[2], 10, 19, z);
                SetField(&w[1], 23, 2, 1);
                SetField(&w[1], 20, 2, 3);
                SetField(&w[1], 12, 8, 92);
            } else {
                SetField(&w[1], 2, 5, 1);
                SetField(&w[0], 20, 8, 0);
                SetField(&w[1], 7, 5, specular);
                SetField(&w[1], 0, 2, 0);
                SetField(&w[2], 10, 19, 0);
                SetField(&w[1], 23, 2, 1);
                SetField(&w[1], 20, 2, 0);
                SetField(&w[1], 12, 8, 20);
            }
        }
        if (mesh && c < mesh->mNumChunks && (flags & 0x101)) {
            addCharRecord(mesh, c, 0, skinned, colours);
            if (((w[1] >> 7) & 0x1F) != 3)
                addCharRecord(mesh, c, 1, envSkinned, colours);
        }
    }
    m_pCurrentDrawState = ds - 1;
    SetField(&m_pCurrentDrawState->m_bitGroups[0], 6, 4, 0);
    SetField(&m_pCurrentDrawState->m_bitGroups[3], 0, 30, 0);
    sCharGhost = 1.0f;
    if (mStatsEvery)
        mStats.mCharMs += GfxNowMs() - t0;
}

/**
 * SSX3_GFX_QUADTEST (a check: GetMeshQuad has no caller on ARA1): logs GetMeshQuad(@p instance, 0) for the first 16
 * instances drawn with a model whose first context has 4 vertices, to compare with model_convert.py's decode.
 */
void cPCGraphicsMan::quadTest(const tInstanceRecord* instance)
{
    static int sOn = -1, sLogged = 0;
    static const void* sSeen[16];
    if (sOn < 0)
        sOn = GfxGetEnv("SSX3_GFX_QUADTEST") != 0;
    if (!sOn || sLogged >= 16)
        return;
    for (int i = 0; i < sLogged; i++)
        if (sSeen[i] == instance)
            return;
    t3Vector p[4];
    t2Vector t[4];
    tARGB c[4];
    int failed = mStats.mMeshQuadsFailed;
    GetMeshQuad(instance, 0, p, t, c);
    mStats.mMeshQuads--;
    if (mStats.mMeshQuadsFailed != failed) {
        mStats.mMeshQuadsFailed = failed;
        return;
    }
    sSeen[sLogged++] = instance;
    for (int i = 0; i < 4; i++)
        HostLog("gfx", "quadtest %08x %d: pos %.9g %.9g %.9g uv %.9g %.9g argb %.9g %.9g %.9g %.9g",
                instance->m_RID, i, p[i].x, p[i].y, p[i].z, t[i].x, t[i].y, c[i].A, c[i].R, c[i].G, c[i].B);
}

/** GetMeshQuad (slot 97) from the model cache (GfxModelMeshQuad: the PS2's packet reads, exactly). */
void cPCGraphicsMan::GetMeshQuad(const tInstanceRecord* instance, int mesh, t3Vector* vert, t2Vector* uv, tARGB* rgb)
{
    GFX_SLOT("GetMeshQuad", "%p, %d", (const void*)instance, mesh);
    float p[4][3], t[4][2], c[4][4];
    mStats.mMeshQuads++;
    if (!GfxModelMeshQuad(instance, mesh, p, t, c)) {
        mStats.mMeshQuadsFailed++;
        return;
    }
    for (int i = 0; i < 4; i++) {
        vert[i].x = p[i][0], vert[i].y = p[i][1], vert[i].z = p[i][2];
        uv[i].x = t[i][0], uv[i].y = t[i][1];
        rgb[i].A = c[i][0], rgb[i].R = c[i][1], rgb[i].G = c[i][2], rgb[i].B = c[i][3];
    }
}

/** The 4-argument RenderModel: the base body forwards to the 7-argument slot (the PS2 class does not override it). */
void cPCGraphicsMan::RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                                 int renderFlags)
{
    cNullGraphicsMan::RenderModel(obj, animMats, texMat, renderFlags);
}

namespace {
/** SSX3_FRAME_CLIPBOXES=1: the frame's ClipBoundBox boxes (world space for cRider::renderClip), for the frame file. */
struct sClipBoxLog {
    float mMin[3], mMax[3];
    int mResult;
};
enum { kMaxClipBoxLog = 2048 };
sClipBoxLog gClipBoxLog[kMaxClipBoxLog];
int gNumClipBoxLog;
int gClipBoxLogOn = -1;
} // namespace

/** ClipBoundBox (slot 93): cNullGraphicsMan's PS2 test, its results counted for SSX3_GFX_STATS. */
int cPCGraphicsMan::ClipBoundBox(const t4Vector& minp, const t4Vector& maxp, const t4Matrix& mat)
{
    int r = cNullGraphicsMan::ClipBoundBox(minp, maxp, mat);
    if (r >= 0 && r < 3)
        mStats.mClip[r]++;
    if (gClipBoxLogOn < 0) {
        const char* e = GfxGetEnv("SSX3_FRAME_CLIPBOXES");
        gClipBoxLogOn = mFrameDir && e && *e != '0';
    }
    if (gClipBoxLogOn && gNumClipBoxLog < kMaxClipBoxLog) {
        sClipBoxLog& b = gClipBoxLog[gNumClipBoxLog++];
        b.mMin[0] = minp.x, b.mMin[1] = minp.y, b.mMin[2] = minp.z;
        b.mMax[0] = maxp.x, b.mMax[1] = maxp.y, b.mMax[2] = maxp.z;
        b.mResult = r;
    }
    return r;
}

/** GetOutCode (slot 91): cNullGraphicsMan's PS2 test, counted for SSX3_GFX_STATS. */
int cPCGraphicsMan::GetOutCode(const t4Vector& point)
{
    int r = cNullGraphicsMan::GetOutCode(point);
    mStats.mOutCodeCalls++;
    mStats.mOutCodeOff += r != 0;
    return r;
}

/** cNullBezierMan's AddPatch hook (GfxSetPatchHook): forwards to @p ctx's patchAdded. */
void cPCGraphicsMan::PatchHook(void* ctx, const tPatchRecord* patch, const unsigned char* edgeLods,
                               const int* textureIds, int clip, int list)
{
    (void)textureIds;
    if (!GfxLean())                     // (online rollback's lean dropped frames: no terrain records)
        ((cPCGraphicsMan*)ctx)->patchAdded(patch, edgeLods, clip, list);
}

/**
 * A patch the patch manager queued (@p list 0-3) becomes a record: its box, coefficient vectors, edge sizes,
 * corner and lightmap UVs, textures and its grid (cPCBezierMan), sorted as the PS2's DrawPatches draws it: chain 1
 * for a uniform patch, chain 2 for a mixed one; the base image and light page as the textures; the state DrawPatches
 * pushes over the game's (layer 2, opaque, ZTST GEQUAL, AREF 0x14, the lightmap blend 8, CLAMP_2 both) with the base
 * CLAMP from flags 0x180000 (emitUniformPatch). ZMSK stays the game's (TERRAIN.md §10): the record's mZWrite. A
 * dropped patch (@p list -1) is counted. Round G1: the 8 x 8 and mixed ones are kept for the snow sparkles.
 */
void cPCGraphicsMan::patchAdded(const tPatchRecord* patch, const unsigned char* edgeLods, int clip, int list)
{
    mFrameHas3D = 1;
    if (list < 0) {
        mStats.mPatchDropped++;
        return;
    }
    mStats.mPatches[list]++;
    mStats.mPatchCrossing += clip != 0;
    sparkleQueue(patch, edgeLods, list);
    unsigned int words[5];
    sortWords(list == 3 ? 2u : 1u, words);
    // Render_B370 (cPS2BezierMan::DrawPatches) on the pushed state, then emitUniformPatch's clamp bits
    words[0] = (words[0] & ~0x3Cu) | 0x30u;
    switch (patch->m_iFlags & 0x180000) {
    case 0x80000:
        words[0] |= 8;
        break;
    case 0x100000:
        words[0] |= 4;
        break;
    case 0x180000:
        words[0] |= 0xC;
        break;
    }
    words[1] &= ~3u;
    words[1] = (words[1] & 0xFE7FFFFFu) | 0x800000u;
    words[1] &= 0xFFCFFFFFu;
    words[1] = (words[1] & 0xFFF00FFFu) | 0x14000u;
    words[1] = (words[1] & ~0x7Cu) | 4u;
    words[1] = (words[1] & ~0xF80u) | 0x400u;
    words[2] = (words[2] & ~0x3E0u) | 0x40u;
    words[2] &= 0xE00003FFu;
    words[4] = (unsigned int)(unsigned short)patch->m_sTextures[0] | (unsigned int)patch->m_sTextures[1] << 16;
    sGfxRecord* r = addRecord(words);
    if (!r)
        return;
    r->mKind = kGfxRecordPatch;
    r->mSource = patch;
    r->mId = patch->m_RID;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r->mWorld[i][j] = i == j ? 1.0f : 0.0f;
    for (int e = 0; e < 3; e++)
        r->mMin[e] = patch->m_fvMin.m[e], r->mMax[e] = patch->m_fvMax.m[e];
    r->mClip = clip;
    r->mFlags = patch->m_iFlags;
    r->mOpacity = 1.0f;
    for (int i = 0; i < 4; i++)
        r->mEdgeLods[i] = edgeLods[i];
    for (int i = 0; i < 3; i++)
        r->mTextures[i] = patch->m_sTextures[i];
    const float(*blocks[4])[4] = {patch->m_fBm0, patch->m_fBm1, patch->m_fBm2, patch->m_fBm3};
    for (int a = 0; a < 4; a++)
        for (int k = 0; k < 4; k++)
            for (int e = 0; e < 3; e++)
                r->mCoeff[4 * a + k][e] = blocks[a][k][e];
    for (int c = 0; c < 4; c++)
        r->mUV[c][0] = patch->m_fUV0[c >> 1][2 * (c & 1)], r->mUV[c][1] = patch->m_fUV0[c >> 1][2 * (c & 1) + 1];
    for (int i = 0; i < 4; i++)
        r->mMapScale[i] = patch->m_fMapScale[i];
    r->mQueue = list;
    r->mGrid = cPCBezierMan::Active() ? cPCBezierMan::Active()->Grid(patch) : 0;
    r->mZWrite = ((words[1] >> 22) & 1) == 0;
    if (patch->m_iFlags & 0x600000)
        ShineMatrix(*GetView(), r->mUvMatrix);  // round V1: the shine pass's (shadows.cpp, queueShadows)
}

/** SSX3_GFX_STATS: every mStatsEvery 3D frames, the mean RenderModel / AddPatch counts per frame. */
void cPCGraphicsMan::endFrameStats()
{
    if (!mFrameHas3D)
        return;
    mFrameHas3D = 0;
    if (!mStatsEvery) {
        memset(&mStats, 0, sizeof mStats);
        return;
    }
    if (++mStats.mFrames < mStatsEvery)
        return;
    const s3dStats& t = mStats;
    float f = 1.0f / (float)t.mFrames;
    int drawn = t.mModelCrossing + t.mModelInside;
    int patches = t.mPatches[0] + t.mPatches[1] + t.mPatches[2] + t.mPatches[3];
    HostLog("gfx", "3D frame %d (%d frames): RenderModel %.1f: %.1f drawn (%.1f inside, %.1f crossing, %.1f of them the"
            " guard band), %.1f culled, %.1f skipped; AddPatch %.1f: %.1f 4x4, %.1f 6x6, %.1f 8x8, %.1f mixed, %.1f"
            " crossing, %.1f dropped", mFrameCount, t.mFrames, t.mModelCalls * f, drawn * f, t.mModelInside * f,
            t.mModelCrossing * f, t.mModelGuard * f, t.mModelOutside * f, t.mModelSkipped * f,
            (patches + t.mPatchDropped) * f, t.mPatches[0] * f, t.mPatches[1] * f, t.mPatches[2] * f,
            t.mPatches[3] * f, t.mPatchCrossing * f, t.mPatchDropped * f);
    HostLog("gfx", "3D frame %d: ClipBoundBox (every caller) %.1f inside, %.1f outside, %.1f crossing; GetOutCode %.1f,"
            " %.1f off screen", mFrameCount, t.mClip[0] * f, t.mClip[1] * f, t.mClip[2] * f, t.mOutCodeCalls * f,
            t.mOutCodeOff * f);
    if (cPCBezierMan::Active()) {
        const cPCBezierMan::sCacheStats& c = cPCBezierMan::Active()->CacheStats();
        HostLog("gfx", "3D frame %d: patch grids %d cached (peak %d): %d built at resolve, %d at AddPatch (%d stale),"
                " %d freed, %d unresolved without one; welded %d boundary vertices (max %.3f cm), %d shared points",
                mFrameCount, c.mLive, c.mPeak, c.mBuilt, c.mLate, c.mStale, c.mFreed, c.mUnknown, c.mWelded,
                (double)c.mWeldMax, c.mWeldPoints);
    }
    HostLog("gfx", "3D frame %d: meshes %.1f records, %.1f triangles; %.1f lit, %.1f without colours, %.1f"
            " without a mesh, %.1f other texgen; GetMeshQuad %d (%d failed)", mFrameCount, t.mMeshRecords * f,
            t.mMeshTriangles * f, t.mModelLit * f, t.mModelNoColours * f, t.mModelNoMesh * f, t.mTexgenOther * f,
            t.mMeshQuads, t.mMeshQuadsFailed);
    HostLog("gfx", "3D frame %d: pass 2 %.1f records (%.1f reflection, %.1f of them from colours; %.1f change the"
            " frame), %.1f other texgen, %.1f without texture 1; terrain shine %.1f passes", mFrameCount,
            t.mPass2Records * f, t.mPass2Reflect * f, t.mPass2Colours * f, t.mPass2Visible * f, t.mPass2Other * f,
            t.mPass2NoTexture * f, t.mShinePasses * f);
    const cPCModelCache::sStats& m = cPCModelCache::Get().Stats();
    HostLog("gfx", "3D frame %d: models %d cached (peak %d, %d vertices): %d built at resolve, %d at a draw (%d stale),"
            " %d freed, %d unresolved without one, %d bad batches; colours %d cached (peak %d): %d at resolve, %d at a"
            " draw (%d stale), %d freed, %d unknown, %d mismatched", mFrameCount, m.mLiveModels, m.mPeakModels,
            m.mLiveVertices, m.mModelsBuilt, m.mModelsLate, m.mModelsStale, m.mModelsFreed, m.mModelsUnknown,
            m.mBadBatches, m.mLiveColours, m.mPeakColours, m.mColoursBuilt, m.mColoursLate, m.mColoursStale,
            m.mColoursFreed, m.mColoursUnknown, m.mColourMismatch);
    const cPCCharCache::sStats& cs = cPCCharCache::Get().Stats();
    HostLog("gfx", "3D frame %d: characters %.1f DrawCharModel (%.1f without a mesh, %.1f short of palette, %.3f ms):"
            " %.1f records, %.1f environment, %.1f vertices, %.1f triangles; parts %d cached (peak %d, %d vertices):"
            " %d converted at resolve, %d at a draw (%d stale), %d freed, %d purged without one", mFrameCount,
            t.mCharCalls * f, t.mCharNoMesh * f, t.mCharShortPalette * f, t.mCharMs * f, t.mCharRecords * f,
            t.mCharEnvRecords * f, t.mCharVertices * f, t.mCharTriangles * f, cs.mLive, cs.mPeak, cs.mLiveVertices,
            cs.mBuilt, cs.mLate, cs.mStale, cs.mFreed, cs.mUnknown);
    HostLog("gfx", "3D frame %d: effects (%.3f ms): trails %.1f (%.1f triangles), wakes %.1f (%.1f triangles),"
            " emitters %.1f static / %.1f dynamic / %.1f colour / %.1f snow, %.1f particles (%.1f quads), grid meshes"
            " %.1f (%.1f triangles), line strips %.1f, fog sprites %.1f", mFrameCount, t.mEffectMs * f, t.mTrails * f,
            t.mTrailTris * f, t.mWakes * f, t.mWakeTris * f, t.mEmitters[0] * f, t.mEmitters[1] * f,
            t.mEmitters[2] * f, t.mEmitters[3] * f, t.mParticles * f, t.mParticleQuads * f, t.mGridMeshes * f,
            t.mGridTris * f, t.mLineStrips * f, t.mFogSprites * f);
    HostLog("gfx", "3D frame %d: textures uploaded %d: %d with the PS2's mip levels, %d mipmapped without (padded or"
            " undecodable: level 0 only); %d from the texture pack (%.1f MB of files)", mFrameCount, mTexUploads,
            mTexChains, mTexNoChain, mTexReplaced, mTexReplacedBytes / 1048576.0);
    memset(&mStats, 0, sizeof mStats);
}

/** Writes "%g" floats of matrix @p m (row by row) to @p f. */
static void WriteMatrix(FILE* f, const char* name, const float* m)
{
    fprintf(f, "%s", name);
    for (int i = 0; i < 16; i++)
        fprintf(f, " %.9g", m[i]);
    fprintf(f, "\n");
}

/**
 * The dumped frame's 3D views and records, DIR/frame_NNNNNN.txt (SSX3_FRAME_DIR): per view the game's view matrix
 * (world -> camera), window, FOV, near / far, Z bias and the list's clip matrix; per record its kind, view, RID,
 * clip, flags, box and position (models) or edge sizes and textures (patches).
 */
void cPCGraphicsMan::writeFrameFile() const
{
    char path[1024];
    snprintf(path, sizeof path, "%s/frame_%06d.txt", mFrameDir, mList.mFrame);
    FILE* f = fopen(path, "w");
    if (!f)
        return;
    fprintf(f, "frame %d views %d records %d\n", mList.mFrame, mList.mNumViews, mList.mNumRecords);
    fprintf(f, "tv %d %.9g %.9g\n", mTVDisplayFormat.mDisplayFormat, mTVDisplayFormat.mfXAspectAdjust,
            mTVDisplayFormat.mfYAspectAdjust);
    for (int v = 0; v < mList.mNumViews && v < kMaxFrameViews; v++) {
        const sFrameCamera& c = mFrameCameras[v];
        fprintf(f, "view %d window %g %g %g %g fov %.9g near %.9g far %.9g zbias %.9g ortho %d\n", v, c.mWindow.X,
                c.mWindow.Y, c.mWindow.W, c.mWindow.H, c.mFov, c.mMinZ, c.mMaxZ, c.mZBias, c.mOrthographic);
        const sProjection& p = c.mProj;
        WriteMatrix(f, "  camera", &c.mView.row[0].x);
        WriteMatrix(f, "  net", &c.mNet.row[0].x);
        WriteMatrix(f, "  screenworld", &c.mScreenWorld.row[0].x);
        WriteMatrix(f, "  guardband", &c.mGuard.row[0].x);
        WriteMatrix(f, "  screenmatrix", &p.mScreenMatrix.row[0].x);
        WriteMatrix(f, "  viewproj", &p.mViewProj.row[0].x);
        WriteMatrix(f, "  guardview", &p.mGuardView.row[0].x);
        const t4Vector* vec[6] = {&p.mClipMin, &p.mClipMax, &p.mScreenScale, &p.mScreenOffset, &p.mGuardScale,
                                  &p.mGuardOffset};
        fprintf(f, "  vectors");
        for (int i = 0; i < 6; i++)
            fprintf(f, " %.9g %.9g %.9g %.9g", vec[i]->x, vec[i]->y, vec[i]->z, vec[i]->w);
        fprintf(f, "\n");
        WriteMatrix(f, "  clip", &mList.mViews[v].mClip[0][0]);
    }
    for (int i = 0; i < gNumClipBoxLog; i++) {
        const sClipBoxLog& b = gClipBoxLog[i];
        fprintf(f, "clipbox %d %.7g %.7g %.7g %.7g %.7g %.7g\n", b.mResult, b.mMin[0], b.mMin[1], b.mMin[2], b.mMax[0],
                b.mMax[1], b.mMax[2]);
    }
    static int meshVerts = -1;
    if (meshVerts < 0) {
        const char* e = GfxGetEnv("SSX3_FRAME_MESHVERTS");
        meshVerts = e && *e != '0';
    }
    for (int i = 0; i < mList.mNumDraws; i++) {
        const sGfxDraw& d = mList.mDraws[i];
        if (d.mRecord < 0)
            continue;
        const sGfxRecord& r = mList.mRecords[d.mRecord];
        if (r.mKind == kGfxRecordMesh && r.mCharPass) {
            // a character chunk (vertices already in world space): its part, pass, counts and world box
            float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
            for (int k = 0; k < r.mNumMeshVertices; k++) {
                const float* p = &r.mMeshVertices[k].mX;
                for (int e = 0; e < 3; e++)
                    lo[e] = p[e] < lo[e] ? p[e] : lo[e], hi[e] = p[e] > hi[e] ? p[e] : hi[e];
            }
            fprintf(f, "char view %d part %.16s %p chunk %u pass %d key %08x tex %d state %08x %08x %08x verts %d tris"
                    " %d box %.7g %.7g %.7g %.7g %.7g %.7g\n", r.mView, (const char*)r.mSource, r.mSource, r.mId,
                    r.mCharPass, GfxPs2SortKey(d.mSortState), d.mState.mTexture, d.mSortState[0], d.mSortState[1],
                    d.mSortState[2], r.mNumMeshVertices, r.mNumMeshIndices / 3, lo[0], lo[1], lo[2], hi[0], hi[1],
                    hi[2]);
            if (meshVerts && r.mCharPass == 1) {
                fprintf(f, "mv");
                for (int k = 0; k < r.mNumMeshVertices; k++)
                    fprintf(f, " %.7g %.7g %.7g", r.mMeshVertices[k].mX, r.mMeshVertices[k].mY,
                            r.mMeshVertices[k].mZ);
                fprintf(f, "\n");
            }
            continue;
        }
        if (r.mKind == kGfxRecordMesh) {
            fprintf(f, "mesh view %d rid %08x key %08x tex %d state %08x %08x %08x tris %d obj", r.mView, r.mId,
                    GfxPs2SortKey(d.mSortState), d.mState.mTexture, d.mSortState[0], d.mSortState[1],
                    d.mSortState[2], r.mNumMeshIndices / 3);
            for (int k = 0; k < 16; k++)
                fprintf(f, " %.9g", r.mWorld[k / 4][k % 4]);
            fprintf(f, "\n");
            if (meshVerts && r.mMeshVertices) {     // SSX3_FRAME_MESHVERTS: the record's vertices in world space
                fprintf(f, "mv");
                for (int k = 0; k < r.mNumMeshVertices; k++) {
                    const sGfxModelVertex& v = r.mMeshVertices[k];
                    for (int e = 0; e < 3; e++)
                        fprintf(f, " %.7g", v.mX * r.mWorld[0][e] + v.mY * r.mWorld[1][e] + v.mZ * r.mWorld[2][e]
                                                + r.mWorld[3][e]);
                }
                fprintf(f, "\n");
            }
            continue;
        }
        fprintf(f, "%s view %d rid %08x clip %d flags %x key %08x box %.9g %.9g %.9g %.9g %.9g %.9g",
                r.mKind == kGfxRecordModel ? "model" : "patch", r.mView, r.mId, r.mClip, r.mFlags,
                GfxPs2SortKey(d.mSortState), r.mMin[0], r.mMin[1], r.mMin[2], r.mMax[0], r.mMax[1], r.mMax[2]);
        if (r.mKind == kGfxRecordModel) {
            fprintf(f, " pos %.9g %.9g %.9g opacity %g mat", r.mWorld[3][0], r.mWorld[3][1], r.mWorld[3][2],
                    r.mOpacity);
            for (int k = 0; k < 16; k++)
                fprintf(f, " %.9g", r.mWorld[k / 4][k % 4]);
            fprintf(f, "\n");
        }
        else
            fprintf(f, " lods %d %d %d %d tex %d %d %d state %08x %08x %08x grid %d\n", r.mEdgeLods[0],
                    r.mEdgeLods[1], r.mEdgeLods[2], r.mEdgeLods[3], r.mTextures[0], r.mTextures[1], r.mTextures[2],
                    d.mSortState[0], d.mSortState[1], d.mSortState[2], r.mGrid != 0);
    }
    fclose(f);
}

// ---- the frame --------------------------------------------------------------------------------------------------

/** Logs the sorted draw list (SSX3_GFX_TRACE=frame). */
void cPCGraphicsMan::traceFrame() const
{
    HostLog("gfx", "frame %d: %d draws, %d vertices, clear %02x%02x%02x", mList.mFrame, mList.mNumDraws,
            mList.mNumVertices, mList.mClear[0], mList.mClear[1], mList.mClear[2]);
    for (int i = 0; i < mList.mNumDraws; i++) {
        const sGfxDraw& d = mList.mDraws[i];
        const sGfxRenderState& s = d.mState;
        const unsigned int* w = d.mSortState;
        if (d.mPass >= 0) {
            const sGfxPass& p = mList.mPasses[d.mPass];
            HostLog("gfx", " %3d pass %d rect %d,%d %dx%d", i, p.mKind, p.mRect[0], p.mRect[1], p.mRect[2],
                    p.mRect[3]);
            continue;
        }
        if (d.mRecord >= 0) {
            const sGfxRecord& r = mList.mRecords[d.mRecord];
            HostLog("gfx", " %3d key %08x st %08x %08x %08x %08x view %d %s rid %08x view3d %d clip %d", i,
                    GfxPs2SortKey(w), w[0], w[1], w[2], w[3], d.mSortView,
                    r.mKind == kGfxRecordModel ? "model" : (r.mKind == kGfxRecordMesh ? "mesh" : "patch"), r.mId,
                    r.mView, r.mClip);
            continue;
        }
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (int k = 0; k < d.mNumVertices; k++) {
            const sGfxVertex& v = mList.mVertices[d.mFirstVertex + k];
            float px = (v.mX / v.mW + 1.0f) * 320.0f, py = (1.0f - v.mY / v.mW) * 224.0f;
            x0 = px < x0 ? px : x0, x1 = px > x1 ? px : x1, y0 = py < y0 ? py : y0, y1 = py > y1 ? py : y1;
        }
        const sGfxVertex& v = mList.mVertices[d.mFirstVertex];
        HostLog("gfx", " %3d key %08x st %08x %08x %08x %08x view %d tex %d tfx %d blend %d%d%d%d/%02x zw %d"
                " v %d (%.1f,%.1f)-(%.1f,%.1f) rgba %02x%02x%02x%02x uv %.3f,%.3f", i, GfxPs2SortKey(w), w[0],
                w[1], w[2], w[3], d.mSortView, s.mTexture, s.mTexFunc, s.mBlendA, s.mBlendB, s.mBlendC, s.mBlendD,
                s.mBlendFix, s.mZWrite, d.mNumVertices, x0, y0, x1, y1, v.mR, v.mG, v.mB, v.mA, v.mU, v.mV);
    }
}

/**
 * DrawFrame: the frame's draws go to the back end in the PS2's order, cleared to the screen clear colour (the PS2
 * clears with mClearColour, alpha 0x80) and shown through the display copy's colour multiplier (DisplayScale); then
 * the null renderer's end of frame (viewport, frame lock, draw state, the frame counter).
 */
void cPCGraphicsMan::DrawFrame()
{
    // Online rollback (round N0A3; sDiscard): a re-simulated tick's frame is built as any other (the frame's lists
    // and queues end as they would) and dropped: no overlay classes, dumps, statistics, perf frame or back end, and
    // the caches' retired entries and the frame arena wait for the next drawn frame (the pacer's kept ticks use them).
    if (!sDiscard)
        classifyOverlay();
    GfxDrawListSortLikePs2(&mList);
    mList.mFrame = mFrameCount;
    GfxUiFrameBuilt(mList.mFrame);              // round LS: pc/ui's lists from now on are the next frame's
    mList.mClear[0] = (unsigned char)(unsigned int)(mClearColour.R * 255.0f);
    mList.mClear[1] = (unsigned char)(unsigned int)(mClearColour.G * 255.0f);
    mList.mClear[2] = (unsigned char)(unsigned int)(mClearColour.B * 255.0f);
    mList.mClear[3] = 0x80;
    DisplayScale(mList.mPresent);
    queueShadows();                             // the rider shadows' targets and terrain projectors (shadows.cpp)
    queuePasses();                              // the full-screen passes at the layer splits (fullscreen.cpp)
    mList.mWide = mHorPlus != 1.0f;             // round S8: projected Hor+ (nullgraphicsman.h)
    mList.mViewLeap = GfxPaceTakeViewLeap();    // round T5F14: a catch-up's leap (framepace.h)
    if (sDiscard) {
        mFrameHas3D = 0;                        // (its draws stay counted in the 3D statistics)
        GfxFrameArenaDiscard();
        if (sUiOnly) {
            // round RJ (setUiOnly): pc/ui's picture alone, over the clear colour; the game's draws are not drawn
            mList.mNumDraws = 0;
            mBackend->BeginFrame(mList);
            mBackend->Draw(mList);
            mBackend->EndFrame(mList);
        }
    } else {
        mList.mOverlayState = GfxOverlayState(mFxLog > 0 && mList.mFrame % mFxLog == 0);  // round S9 (overlaystate.cpp)
        if (mList.mFrame == mTraceFrame)
            traceFrame();
        if (mFrameDir && mList.mNumRecords && mList.mFrame % mFrameEvery == 0)
            writeFrameFile();
        endFrameStats();
        GfxVersionLabelUpdate();                // round VS: the version label's mask, once the game's font is there
        PlatPerfGameFrame(mList.mFrame);        // round P1: a game frame (TICK TIME; the latency's pad lines)
        mBackend->BeginFrame(mList);
        mBackend->Draw(mList);
        mBackend->EndFrame(mList);
        if (cPCBezierMan::Active())
            cPCBezierMan::Active()->EndFrame(); // the grids unresolved during the frame: no record points at them now
        cPCModelCache::Get().EndFrame();        // likewise the meshes and colours
        cPCCharCache::Get().EndFrame();         // and the purged character parts
        GfxFrameArenaReset();                   // the skinned vertices and lit colours
    }
    gNumClipBoxLog = 0;
    GfxUiFrameReset();                          // round S10: the UI tags (uigroups.cpp)
    GfxDrawListReset(&mList);
    mNumFrameViews = 0;
    mNumFrameScissors = 0;
    cNullGraphicsMan::DrawFrame();
}
