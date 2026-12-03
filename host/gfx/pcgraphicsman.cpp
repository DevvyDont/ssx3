// Host platform layer: plat/gfx, the PC renderer's front end (see pcgraphicsman.h).

#include <string.h>

#include "swbackend.h"
#include "d3d11backend.h"
#include "texdecode.h"
#include "../plat/hostlog.h"

#include <stdio.h>

#include "pcgraphicsman.h"
#include "nullfactories.h"
#include "bezierman.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "render/font.h"
#include "world/instancerecord.h"
#include "world/worldrecords.h"
#include "world/patchrecord.h"
#pragma clang diagnostic pop

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern int cRenderToggles_m_DisableMeshes;

// ---- the factory ------------------------------------------------------------------------------------------------

/**
 * cGraphicsMan_construct (replaced, host/replaced_functions.txt): on the PS2 it allocates 0x75E0 bytes tagged
 * "PS2GraphicsMan" and constructs a cPS2GraphicsMan. The host constructs the PC renderer (SSX3_GFX=null: the null one)
 * in the game's arena; the base constructor publishes it in cGraphicsMan_TheGraphicsMan, and cSSXApp::init stores it
 * in GrMan and calls Init.
 */
extern "C" void* cGraphicsMan_construct(void)
{
    const char* which = GfxGetEnv("SSX3_GFX");
    if (which && !strcmp(which, "null"))
        return NullGraphicsManConstruct();
    void* mem = cMemMan_alloc((int)sizeof(cPCGraphicsMan), "PCGraphicsMan", 0, 0);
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

cPCGraphicsMan::cPCGraphicsMan()
{
    memset(&mList, 0, sizeof mList);
    memset(mTexFunc, kGfxTfxModulate, sizeof mTexFunc);
    mNumFrameViews = 0;
    mNumFrameScissors = 0;
    mBackend = CreateBackend(&mBackendName);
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
    mFrameDir = GfxGetEnv("SSX3_FRAME_DIR");
    const char* every = GfxGetEnv("SSX3_FRAME_EVERY");
    mFrameEvery = 0;
    for (const char* c = every; c && *c >= '0' && *c <= '9'; c++)
        mFrameEvery = mFrameEvery * 10 + (*c - '0');
    if (mFrameEvery < 1)
        mFrameEvery = 1;
    GfxSetPatchHook(PatchHook, this);
}

cPCGraphicsMan::~cPCGraphicsMan()
{
    GfxSetPatchHook(0, 0);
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

/** Decodes texture @p id (level 0, the GS's pow2 size) from what the game described and gives it to the back end. */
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
    mBackend->CreateTexture(id, pw, ph, rgba);
    GfxFreeTexture(rgba);
}

int cPCGraphicsMan::AddTexture(const SHAPE* shape, const char* name, int lockType, int copyMem, int bindId)
{
    int id = cNullGraphicsMan::AddTexture(shape, name, lockType, copyMem, bindId);
    mTexFunc[id] = kGfxTfxModulate;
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
    uploadTexture(id);
    return id;
}

void cPCGraphicsMan::SetNewTextureData(int texId, const SHAPE* shape, int copyMem)
{
    cNullGraphicsMan::SetNewTextureData(texId, shape, copyMem);
    uploadTexture(texId);
}

void cPCGraphicsMan::SetNewTextureData1(int texId, const char* data, unsigned int width, unsigned int height,
                                        unsigned int mipmaps, int texelType, int clutType, const char* clut,
                                        int copyMem)
{
    cNullGraphicsMan::SetNewTextureData1(texId, data, width, height, mipmaps, texelType, clutType, clut, copyMem);
    uploadTexture(texId);
}

void cPCGraphicsMan::RemoveTexture(int texId)
{
    if (validTexture(texId))
        mBackend->DestroyTexture(texId);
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
 * index goes into word 2 of the game's current draw state, then the state is copied with the view index.
 */
sGfxVertex* cPCGraphicsMan::addDraw(int numVertices, int perspective)
{
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x1Fu) | (unsigned int)(scissorIndex() & 0x1F);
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
    return GfxDrawListAdd(&mList, st, numVertices, words, viewIndex(screenWorld()));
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
 * RenderTriStrip (cPS2GraphicsMan::RenderTriStrip): VU1 program 3 transforms each vertex by the view and the screen
 * matrix; the GS gets RGBAQ from the vertex's colour words (low byte each) and ST / Q = (u, v) / one. The draw state's
 * program bits are 3 while the record is queued, and cleared after.
 */
void cPCGraphicsMan::RenderTriStrip(int numVerts, tBxVertex* src, int isStatic)
{
    GFX_SLOT("RenderTriStrip", "%d, %p, %d", numVerts, (void*)src, isStatic);
    if (numVerts < 3)
        return;
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0xC0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    t4Matrix m = screenWorld();
    sGfxVertex* out = addDraw((numVerts - 2) * 3, !mViewport.mOrthographic);
    if (out) {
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
    }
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
    addSprite(lo, hi, PackRgba((int)(colour.R * 128.0f), (int)(colour.G * 128.0f), (int)(colour.B * 128.0f),
                               (int)(colour.A * 128.0f)));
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
    }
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

/**
 * RenderModel (cPS2GraphicsMan_RenderModel's entry, tools/.harness/results_host draft): nothing with the mesh render
 * toggle set or opacity 0; unless @p flags has 0x400 the instance box is clipped (ClipBoundBox, slot 93) against the
 * net matrix: outside returns, crossing is retested against the guard band and sets flags 0x20 unless inside it. The
 * record keeps the instance, @p bmat, the box and the clip result; it is sorted as a chain-3 record of the current draw
 * state, in layer 7 with Z writes off and depth-sorted by the object's distance (CalcSortZ) for model flag 8, depth-
 * sorted for opacity below 1. TODO(S3): per mesh context: textures, the material's blend and sort state, the
 * translucent double draw, the mesh hierarchy.
 */
void cPCGraphicsMan::RenderModel(const tInstanceRecord* instance, const tMaterialBlockRecord* material,
                                 const t4Matrix& bmat, float opacity, const t4Matrix* animMats,
                                 const t4Matrix* texMat, int flags)
{
    GFX_SLOT("RenderModel", "%p, %g, 0x%x", (const void*)instance, opacity, flags);
    (void)material, (void)animMats, (void)texMat;
    mStats.mModelCalls++;
    mFrameHas3D = 1;
    if (cRenderToggles_m_DisableMeshes != 0 || opacity == 0.0f || !instance) {
        mStats.mModelSkipped++;
        return;
    }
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
        // the draft's SetDepthState_RM: alpha-sort mode 2 keyed by Depth_RM of the object's position
        const t4Vector& p = bmat.row[3];
        const t4Matrix& n = mNetMatrix;
        float w = n.row[0].w * p.x + n.row[1].w * p.y + n.row[2].w * p.z + n.row[3].w * p.w;
        const t4Vector& sz = mViewport.mProj.mSortZScale;
        float depth = w * sz.w;
        depth = depth < 0.0f ? 0.0f : (depth > sz.x ? sz.x : depth);
        unsigned int key = (unsigned int)(int)depth & 0xFFFFu;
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

/** The 4-argument RenderModel: the base body forwards to the 7-argument slot (the PS2 class does not override it). */
void cPCGraphicsMan::RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                                 int renderFlags)
{
    cNullGraphicsMan::RenderModel(obj, animMats, texMat, renderFlags);
}

/** ClipBoundBox (slot 93): cNullGraphicsMan's PS2 test, its results counted for SSX3_GFX_STATS. */
int cPCGraphicsMan::ClipBoundBox(const t4Vector& minp, const t4Vector& maxp, const t4Matrix& mat)
{
    int r = cNullGraphicsMan::ClipBoundBox(minp, maxp, mat);
    if (r >= 0 && r < 3)
        mStats.mClip[r]++;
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
    ((cPCGraphicsMan*)ctx)->patchAdded(patch, edgeLods, clip, list);
}

/**
 * A patch the patch manager queued (@p list 0-3) becomes a record: its box, coefficient vectors, edge sizes,
 * corner and lightmap UVs, textures and its grid (cPCBezierMan), sorted as the PS2's DrawPatches draws it: chain 1
 * for a uniform patch, chain 2 for a mixed one; the base image and light page as the textures; the state DrawPatches
 * pushes over the game's (layer 2, opaque, ZTST GEQUAL, AREF 0x14, the lightmap blend 8, CLAMP_2 both) with the base
 * CLAMP from flags 0x180000 (emitUniformPatch). ZMSK stays the game's (TERRAIN.md §10): the record's mZWrite. A
 * dropped patch (@p list -1) is counted.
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
    for (int i = 0; i < mList.mNumDraws; i++) {
        const sGfxDraw& d = mList.mDraws[i];
        if (d.mRecord < 0)
            continue;
        const sGfxRecord& r = mList.mRecords[d.mRecord];
        fprintf(f, "%s view %d rid %08x clip %d flags %x key %08x box %.9g %.9g %.9g %.9g %.9g %.9g",
                r.mKind == kGfxRecordModel ? "model" : "patch", r.mView, r.mId, r.mClip, r.mFlags,
                GfxPs2SortKey(d.mSortState), r.mMin[0], r.mMin[1], r.mMin[2], r.mMax[0], r.mMax[1], r.mMax[2]);
        if (r.mKind == kGfxRecordModel)
            fprintf(f, " pos %.9g %.9g %.9g opacity %g\n", r.mWorld[3][0], r.mWorld[3][1], r.mWorld[3][2],
                    r.mOpacity);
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
        if (d.mRecord >= 0) {
            const sGfxRecord& r = mList.mRecords[d.mRecord];
            HostLog("gfx", " %3d key %08x st %08x %08x %08x %08x view %d %s rid %08x view3d %d clip %d", i,
                    GfxPs2SortKey(w), w[0], w[1], w[2], w[3], d.mSortView,
                    r.mKind == kGfxRecordModel ? "model" : "patch", r.mId, r.mView, r.mClip);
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
    GfxDrawListSortLikePs2(&mList);
    mList.mFrame = mFrameCount;
    mList.mClear[0] = (unsigned char)(unsigned int)(mClearColour.R * 255.0f);
    mList.mClear[1] = (unsigned char)(unsigned int)(mClearColour.G * 255.0f);
    mList.mClear[2] = (unsigned char)(unsigned int)(mClearColour.B * 255.0f);
    mList.mClear[3] = 0x80;
    DisplayScale(mList.mPresent);
    if (mList.mFrame == mTraceFrame)
        traceFrame();
    if (mFrameDir && mList.mNumRecords && mList.mFrame % mFrameEvery == 0)
        writeFrameFile();
    endFrameStats();
    mBackend->BeginFrame(mList);
    mBackend->Draw(mList);
    mBackend->EndFrame(mList);
    if (cPCBezierMan::Active())
        cPCBezierMan::Active()->EndFrame();     // the grids unresolved during the frame: no record points at them now
    GfxDrawListReset(&mList);
    mNumFrameViews = 0;
    mNumFrameScissors = 0;
    cNullGraphicsMan::DrawFrame();
}
