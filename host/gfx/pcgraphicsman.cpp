// Host platform layer: plat/gfx, the PC renderer's front end (see pcgraphicsman.h).

#include <string.h>

#include "pcgraphicsman.h"
#include "swbackend.h"
#include "d3d11backend.h"
#include "texdecode.h"
#include "../plat/hostlog.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "render/font.h"
#pragma clang diagnostic pop

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);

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
}

cPCGraphicsMan::~cPCGraphicsMan()
{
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
    mBackend->BeginFrame(mList);
    mBackend->Draw(mList);
    mBackend->EndFrame(mList);
    GfxDrawListReset(&mList);
    mNumFrameViews = 0;
    mNumFrameScissors = 0;
    cNullGraphicsMan::DrawFrame();
}
