#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "render/2drender.h"
#include "camera/camera.h"
#include "util/surfprop.h"
#include "render/particle.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "visualfx/snowfall.h"
#include "visualfx/lensfx.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "be/beintnewrace.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rideranim.h"
#include "visualfx/splashfx.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/worldlightman.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
static inline float wakeClampD0B8(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_getHaloRadius);
#ifdef SKIP_ASM
/**
 * Returns the radius of a light halo type: 180 for 0x10, 100 for 0x20, 350 for 0x40, otherwise 0.
 *
 * The halo resolver reaches it through getHaloRadius (cChunkResolve_resolveHalo); cLightHalo_Render draws the halos with
 * the same sizes.
 *
 * @param type  the halo type bits (flags & 0x70)
 * @return the radius
 */
float cLensFxMan::getHaloRadius(int type)
{
    switch (type) {
    case tHaloRecord::kHaloType_Medium:
        return 180.0f;
    case tHaloRecord::kHaloType_Small:
        return 100.0f;
    case tHaloRecord::kHaloType_Large:
        return 350.0f;
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cHalo_cHalo__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a halo: does nothing.
 *
 * cLensFxMan_cLensFxMan runs it on each of its halo slots, and the sun halo constructor (src/seg/seg_1F1548.cpp) on its
 * base.
 */
cHalo::cHalo()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLightHalo_Render);
#ifdef SKIP_ASM
// t4Vector with the On Tour constructors the halo temporaries below use (t4Vector(float, float, float, float),
// t4Vector(const t3vect&, float)).
struct t4VectorInit : t4Vector {
    t4VectorInit(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    t4VectorInit(const t3Vector& v, const float& aw) // [O] t4Vector(const t3vect&, float); cLightHalo_Process
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = aw;
    }
};

// Sets one field of the current draw state's second state word.
static inline void rsSetA_2868(cPS2GraphicsMan* ctx, int mask, int shift, int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[1] = ((int)ctx->m_pCurrentDrawState->m_bitGroups[1] & ~mask)
        | ((v << shift) & mask);
}

extern "C" void cLightHalo_Render(cLightHalo* self, int idx);

/**
 * Draws one light halo as a camera-facing sprite in the halo's colour.
 *
 * Does nothing unless the halo is on screen (+0x2C). The colour's red, green and blue are the halo record's (+0x20)
 * vector at +0x10 normalised to unit length. With a z-buffer sample (+0x2E) the alpha is the record's visibility for
 * view @p idx (+0x40 + 4 * @p idx) and the render state's flag A bits 23-24 are set to 2, otherwise the alpha is 1 with
 * bits 23-24 = 1; bits 20-21 are cleared and bits 12-19 set to 20 either way. Skips a non-positive alpha. The halo type
 * (record flags & 0x70) picks the texture and size: 0x10 effect texture 53 at 180, 0x20 effect texture 54 at 100,
 * 0x40 effect texture 53 at 350. Draws at the record's position (+0x1C) with UVs 0..1 and rotation +0x28 through GrMan
 * virtual slot 79 (DrawRotatedSprite). cLensFxMan_DrawLens calls it for every halo on screen.
 *
 * @param idx  the view index
 */
void cLightHalo::Render(int idx)
{
    if (mbOnScreen == 0) {
        return;
    }
    t3Vector n;
    tHaloRecord* haloRecord = mpHalo;
    float x = haloRecord->m_fvColor[0];
    float y = haloRecord->m_fvColor[1];
    float z = haloRecord->m_fvColor[2];
    float len = SqrtF(x * x + y * y + z * z);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        n.x = x * inv;
        n.y = y * inv;
        n.z = z * inv;
    } else {
        n.x = haloRecord->m_fvColor[0];
        n.y = haloRecord->m_fvColor[1];
        n.z = haloRecord->m_fvColor[2];
    }
    tARGB col;
    col.R = n.x;
    col.G = n.y;
    col.B = n.z;
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (mbRequestZSample != 0) {
        col.A = mpHalo->m_fOcclude[idx];
        rsSetA_2868(ctx, 0x1800000, 23, 2);
        rsSetA_2868(ctx, 0x300000, 20, 0);
        rsSetA_2868(ctx, 0xFF000, 12, 20);
    } else {
        col.A = 1.0f;
        rsSetA_2868(ctx, 0x1800000, 23, 1);
        rsSetA_2868(ctx, 0x300000, 20, 0);
        rsSetA_2868(ctx, 0xFF000, 12, 20);
    }
    if (col.A <= 0.0f) {
        return;
    }
    float size = 0.0f;
    switch ((unsigned int)(((int)(mpHalo)->m_iFlags) & 0x70)) {
    case tHaloRecord::kHaloType_Medium:
        *ctx->m_pCurrentDrawState->m_textureState.m_texid = ctx->getEffectTexMap(53);
        size = 180.0f;
        break;
    case tHaloRecord::kHaloType_Small:
        *ctx->m_pCurrentDrawState->m_textureState.m_texid = ctx->getEffectTexMap(54);
        size = 100.0f;
        break;
    case tHaloRecord::kHaloType_Large:
        *ctx->m_pCurrentDrawState->m_textureState.m_texid = ctx->getEffectTexMap(53);
        size = 350.0f;
        break;
    }
    tHaloRecord* drawRecord = mpHalo;
    ctx->DrawRotatedSprite(t4VectorInit(drawRecord->m_fvWorldPos[0],
                                        drawRecord->m_fvWorldPos[1],
                                        drawRecord->m_fvWorldPos[2], 1.0f),
                           t2Vector(size, size), t2Vector(0.0f, 0.0f), t2Vector(1.0f, 1.0f), col, mAngle, 2);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLightHalo_Process);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// t3Vector with On Tour's t3Vector(float, float, float) constructor.
struct t3VectorInit : t3Vector {
    t3VectorInit(const float& ax, const float& ay, const float& az)
    {
        x = ax;
        y = ay;
        z = az;
    }
};


static inline int clampI_2B00(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/**
 * Projects a light halo for a view: decides whether it is on screen and sets its z-sample rectangles, depth and angle.
 *
 * Clips the halo record's position (+0x20, +0x1C) with GrMan virtual slot 91: when clipped, clears +0x2C and +0x2E.
 * Otherwise it sets +0x2C and projects the point with slot 92; at a depth (z * 2^-24) of 0.005 or less it stops there.
 * Else it sets +0x2E, the sample rectangle +0x0..+0xC (depth * 800 by depth * 400 pixels, clamped to 16 by 8, centred
 * on the point) and the 16 by 8 rectangle +0x10..+0x1C clamped inside the view rectangle (mViewRect). +0x24 becomes
 * the projected depth of the point moved toward the camera by 100, 80 or 200 units by type (along the view matrix's
 * z column, mViewMat rows 0..2 .z), and +0x28 the angle (screen x mapped to -1..1) * pi/2. cLensFxMan_ProcessLens
 * calls it for each halo of the view.
 *
 * @param viewInfo  the view information ([O] tViewInfo): its view rectangle and view matrix
 */
void cLightHalo::Process(tViewInfo& viewInfo)
{
    cLightHalo* self = this;
    cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
    t4Vector pos;
    pos.x = self->mpHalo->m_fvWorldPos[0];
    pos.y = self->mpHalo->m_fvWorldPos[1];
    pos.z = self->mpHalo->m_fvWorldPos[2];
    pos.w = 1.0f;
    if (obj->GetOutCode(pos)) {
        self->mbOnScreen = 0;
        self->mbRequestZSample = 0;
    } else {
        self->mbOnScreen = 1;
        t4Vector scr = obj->GetScreenCoord(pos);
        float depth = scr.z * 5.960465e-8f;
        if (depth <= 0.005f) {
            return;
        }
        {
            int w = (int)(depth * 800.0f);
            int pixelHeight = (int)(depth * 400.0f);
            self->mbRequestZSample = 1;
            int cw = clampI_2B00(w, 1, 16);
            pixelHeight = clampI_2B00(pixelHeight, 1, 8);
            self->mZRect.X = scr.x - (float)(cw >> 1);
            self->mZRect.Y = scr.y - (float)(pixelHeight >> 1);
            self->mZRect.W = (float)cw;
            self->mZRect.H = (float)pixelHeight;
            self->mZSRect.X = scr.x - 8.0f;
            self->mZSRect.Y = scr.y - 4.0f;
            self->mZSRect.W = 16.0f;
            self->mZSRect.H = 8.0f;
            self->mZSRect.X = wakeClampD0B8(self->mZSRect.X, 0.0f,
                (viewInfo.mViewRect.X + viewInfo.mViewRect.W) - self->mZSRect.W);
            self->mZSRect.Y = wakeClampD0B8(self->mZSRect.Y, 0.0f,
                (viewInfo.mViewRect.Y + viewInfo.mViewRect.H) - self->mZSRect.H);
            float pullBack = 0.0f;
            switch ((unsigned int)(((int)(self->mpHalo)->m_iFlags) & 0x70)) {
            case tHaloRecord::kHaloType_Medium:
                pullBack = 100.0f;
                break;
            case tHaloRecord::kHaloType_Small:
                pullBack = 80.0f;
                break;
            case tHaloRecord::kHaloType_Large:
                pullBack = 200.0f;
                break;
            }
            t3Vector viewDir;
            viewDir.x = viewInfo.mViewMat.row[0].z;
            viewDir.y = viewInfo.mViewMat.row[1].z;
            viewDir.z = viewInfo.mViewMat.row[2].z;
            t4Vector lp = Vec4SubNoClobber(pos, t4VectorInit(t3VectorInit(viewDir.x * pullBack, viewDir.y * pullBack,
                                                              viewDir.z * pullBack), 0.0f));
            t4Vector sc = obj->GetScreenCoord(lp);
            self->mZDist = sc.z;
            // screen x mapped to -1..1, then to an angle
            float screenFrac = scr.x - viewInfo.mViewRect.X;
            screenFrac = (screenFrac + screenFrac) / viewInfo.mViewRect.W - 1.0f;
            self->mAngle = screenFrac * 1.5707964f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_cLensFxMan);
#ifdef SKIP_ASM
extern int cLensFxMan_mbDrawSun;

/**
 * Constructs the lens effects manager base: its element arrays, then registers its callback with the graphics
 * manager.
 *
 * g++ builds the 2 x 256 halos mLightHalo (cHalo_cHalo) and the two suns mSunHalo (cSunHalo::cSunHalo); it sets
 * mbLocked to 1 and clears both views' mNumHalo. It then passes _drawFrameCallBack
 * and itself to graphics manager slot 117 and sets cLensFxMan_mbDrawSun. The PS2 version's constructor
 * (cPS2LensFxMan_cPS2LensFxMan) calls this.
 */
cLensFxMan::cLensFxMan()
{
    mbLocked = 1;
    {
        // both views' halo counts in each bank
        for (int bank = 0; bank < 1; bank++) {
            mNumHalo[bank][0] = 0;
            mNumHalo[bank][1] = 0;
        }
    }
    cGraphicsMan_TheGraphicsMan->SetLensFXCallBack((void*)_drawFrameCallBack, (void*)this);
    cLensFxMan_mbDrawSun = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_Reset__FPvi);
#ifdef SKIP_ASM
/**
 * Empties the lens manager's halo list for one view: sets its count (+0x60 + 4 * @p i) to 0.
 *
 * cGame_renderLightHalos calls it on the game's LensFxMan before adding the view's halos.
 *
 * @param i  the view index
 */
void cLensFxMan::Reset(int i)
{
    mNumHalo[0][i] = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_AddHalo);
#ifdef SKIP_ASM
/**
 * Adds a halo record to the lens manager's list for one view.
 *
 * Writes the next halo of view @p i (mLightHalo[0][i][mNumHalo[0][i]]): its record is @p haloRecord, and the
 * on-screen and sample flags and mAngle are cleared; then the count goes up. There is no bound check against the 256
 * slots. AddLightHalos calls it for each record.
 *
 * @param haloRecord  the halo record
 * @param i  the view index
 */
void cLensFxMan::AddHalo(tHaloRecord* haloRecord, int i)
{
    int n = mNumHalo[0][i];
    mLightHalo[0][i][n].mpHalo = haloRecord;
    mLightHalo[0][i][n].mbOnScreen = 0;
    mLightHalo[0][i][n].mbRequestZSample = 0;
    mLightHalo[0][i][n].mAngle = 0;
    mNumHalo[0][i]++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_AddLightHalos);
#ifdef SKIP_ASM
/**
 * Adds an array of halo records to the lens manager's list for one view (AddHalo for each).
 *
 * cGame_renderLightHalos calls it twice, with clip codes 0 and 2.
 *
 * @param halos  the halo records
 * @param count  number of records
 * @param ignored  the clip code, unused
 * @param i  the view index
 */
void cLensFxMan::AddLightHalos(tHaloRecord** halos, int count, int ignored, int i)
{
    int n;
    for (n = 0; n < count; n++) {
        AddHalo(halos[n], i);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", _$_10cLensFxMan);
#ifdef SKIP_ASM
/**
 * Destroys the lens effects manager: unregisters its graphics-manager callback (GrMan slot 117 with 0, 0), clears
 * cLensFxMan_mbDrawSun (g++ frees the object when bit 0 of its flags is set).
 */
cLensFxMan::~cLensFxMan()
{
    cGraphicsMan_TheGraphicsMan->SetLensFXCallBack(0, (void*)(0));
    cLensFxMan_mbDrawSun = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_render);
#ifdef SKIP_ASM
extern "C" void cLensFxMan_ProcessLens(cLensFxMan* self, int i);

/**
 * Renders the light halos of one view: processes them (cLensFxMan_ProcessLens), then draws them (cLensFxMan_DrawLens).
 *
 * cGame_renderLightHalos calls it on the game's LensFxMan.
 *
 * @param i  the view index
 */
void cLensFxMan::render(int i)
{
    ProcessLens(i);
    cLensFxMan_DrawLens(this, i);
}
#endif


//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan__drawFrameCallBack__FPv);
#ifdef SKIP_ASM
/**
 * Frame callback of the lens manager: runs cLensFxMan_SampleLens (the visibility sampling) on it.
 *
 * cLensFxMan_cLensFxMan registers it with the graphics manager, passing the manager as the parameter.
 *
 * @param data  the lens manager (the callback's registered parameter)
 */
void cLensFxMan::_drawFrameCallBack(void* data)
{
    cLensFxMan_SampleLens((cLensFxMan*)data);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_SampleLens);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sLight3130 {
    char pad0[0x40];
    float vis[2];               // 0x40, per view
};

struct sHalo3130 {
    char pad0[0x20];
    sLight3130* light;          // 0x20
    char pad24[0xA];
    unsigned short active;      // 0x2E
};

struct sSun3130 {
    char pad0[0x2E];
    unsigned short active;      // 0x2E
    char pad30[0x204 - 0x30];
    float vis;                  // 0x204
    char pad208[0x210 - 0x208];
} __attribute__((aligned(16)));

typedef sVEntry<int(void*, void*, float*)> sVE3130;

struct sLens3130 {
    char pad0[0x60];
    int haloCount[1][2];        // 0x60
    sHalo3130 halos[1][2][256]; // 0x68
    char pad6068[8];
    sSun3130 suns[1][2];        // 0x6070
    int viewCount;              // 0x6490
    int mbLocked;               // 0x6494
    int pad6498;
    sVE3130* vt;                // 0x649C
};

// PORT: retail reads the "previous" bank [!bufferId] = [1] although the arrays have one bank (an out-of-range read in
// the original). These two views give that read a second bank in range, so no compiler can treat it as undefined;
// it reads the same memory after the first bank as retail. A port should give the class a real previous bank.
struct sLensHaloBanks3130 {
    char pad0[0x68];
    sHalo3130 halos[2][2][256]; // 0x68
};


/**
 * Samples the z-buffer visibility of the sun and of every active light halo, per view.
 *
 * Does nothing while +0x6494 is set. For each of the +0x6490 views: when cLensFxMan_mbDrawSun is set and the view's sun
 * (+0x6070, 0x210 bytes each) is active (+0x2E), stores the value from the manager's virtual slot 4 (sun, &value) at
 * the sun's +0x204, keeping the previous bank's value when the slot returns 0. Each active halo of the view does the
 * same into its record's visibility for that view (record +0x40 + 4 * view). The arrays have one bank, so the
 * previous-bank read goes past it (see the code's note). cLensFxMan__drawFrameCallBack calls it once a frame.
 *
 * @param selfp  the lens manager (this)
 */
// FAKEMATCH: the invented zero-valued bank index `int bufferId = 0;` (as landed cLensFxMan_DrawLens's `bank`), so
// retail's
// zeroed register times 0x6000 is kept; plain form (constant bank 0, prev bank 1 through the same views) 79.77%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" void cLensFxMan_SampleLens(cLensFxMan* selfp)
{
#if RETAIL_VTABLES
    sLens3130* self = (sLens3130*)selfp;
    if (self->mbLocked == 0) {
#else
    if (selfp->mbLocked == 0) {
#endif /* RETAIL_VTABLES */
        // Double-buffered state with a bank dimension of one: bank 0 is current, the previous bank is !bufferId.
        int bufferId = 0;
        if (cLensFxMan_mbDrawSun != 0) {
#if RETAIL_VTABLES
            for (int viewIdx = 0; viewIdx < self->viewCount; viewIdx++) {
                int prev = !bufferId;
                if (self->suns[bufferId][viewIdx].active != 0) {
#else
            for (int viewIdx = 0; viewIdx < selfp->mNumViews; viewIdx++) {
                if (selfp->mSunHalo[bufferId][viewIdx].mbRequestZSample != 0) {
#endif /* RETAIL_VTABLES */
                    float visibility = 0;
#if RETAIL_VTABLES
                    sVE3130* vEntry = &self->vt[4];
                    if (vEntry->fn(vthis(self, *vEntry), &self->suns[bufferId][viewIdx], &visibility)) {
#else
                    if (selfp->sampleZBuffer(&selfp->mSunHalo[bufferId][viewIdx], &visibility)) {
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
                        self->suns[bufferId][viewIdx].vis = visibility;
                    } else {
                        self->suns[bufferId][viewIdx].vis = ((sSun3130 (*)[2])&((cLensFxMan*)self)->mSunHalo[0])[prev][viewIdx].vis;
                    }
#else
                        selfp->mSunHalo[bufferId][viewIdx].mfOcclude = visibility;
                    }
                    // Retail's else copies the previous bank's value from past the one-bank array (the PORT note
                    // above); with no previous bank the host keeps the last value.
#endif /* RETAIL_VTABLES */
                }
            }
        }
#if RETAIL_VTABLES
        for (int viewIdx = 0; viewIdx < self->viewCount; viewIdx++) {
            int prev = !bufferId;
            for (int i = 0; i < self->haloCount[bufferId][viewIdx]; i++) {
                if (self->halos[bufferId][viewIdx][i].active != 0) {
#else
        for (int viewIdx = 0; viewIdx < selfp->mNumViews; viewIdx++) {
            for (int i = 0; i < selfp->mNumHalo[bufferId][viewIdx]; i++) {
                if (selfp->mLightHalo[bufferId][viewIdx][i].mbRequestZSample != 0) {
#endif /* RETAIL_VTABLES */
                    float visibility = 0;
#if RETAIL_VTABLES
                    sVE3130* vEntry = &self->vt[4];
                    if (vEntry->fn(vthis(self, *vEntry), &self->halos[bufferId][viewIdx][i], &visibility)) {
#else
                    if (selfp->sampleZBuffer(&selfp->mLightHalo[bufferId][viewIdx][i], &visibility)) {
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
                        self->halos[bufferId][viewIdx][i].light->vis[viewIdx] = visibility;
                    } else {
                        self->halos[bufferId][viewIdx][i].light->vis[viewIdx] = ((sLensHaloBanks3130*)self)->halos[prev][viewIdx][i].light->vis[viewIdx];
                    }
#else
                        selfp->mLightHalo[bufferId][viewIdx][i].mpHalo->m_fOcclude[viewIdx] = visibility;
                    }
                    // As for the sun: retail's previous-bank read has no host counterpart; the host keeps the value.
#endif /* RETAIL_VTABLES */
                }
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_ProcessLens);
#ifdef SKIP_ASM
extern "C" void cSunHalo_Process(void* emit, tViewInfo* viewInfo, int idx);

/**
 * Prepares one view's halos: stores the view's rectangle, matrix and projection values, then processes the sun and each
 * halo.
 *
 * Fills mViewInfo.mViewRect from GrMan virtual slot 28 (the view rectangle), copies the matrix from slot 35 to
 * mViewInfo.mViewMat and gets mFOV, mZNear and mZFar from slot 30. Then processes view @p idx's sun (mSunHalo[@p idx])
 * with cSunHalo_Process and each of its halos with cLightHalo_Process. cLensFxMan_render calls it.
 *
 * @param idx  the view index
 */
void cLensFxMan::ProcessLens(int idx)
{
    cLensFxMan* self = this;
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    tRect viewRect = ctx->GetViewportWindow();
    self->mViewInfo.mViewRect = viewRect;
    {
        Mat4CopyVolatile(&self->mViewInfo.mViewMat, (t4Matrix*)ctx->GetView());
    }
    int i = 0;
    {
        ctx->GetViewportPerspective(self->mViewInfo.mFOV, self->mViewInfo.mZNear, self->mViewInfo.mZFar);
    }
    cSunHalo* suns = self->mSunHalo[0];
    cSunHalo_Process(&suns[idx], &self->mViewInfo, idx);
    if (i < self->mNumHalo[0][idx]) {
        cLightHalo (*viewHalos)[256] = self->mLightHalo[0];
        cLightHalo* halo = viewHalos[idx];
        do {
            halo->Process(self->mViewInfo);
            i++;
            halo++;
        } while (i < self->mNumHalo[0][idx]);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_DrawLens);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the invented zero-valued index `bank` over size-1 leading array dimensions (cnt / strip / blk[1][...]), so
// retail's zero register times 0x6000 is kept; plain form (no bank dimension) 94.97%. Byte-identical and behaves like
// the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
struct sBW3478Blk { char d[0x210]; };

struct sBW3478Data {
    char pad0[0x60];
    int cnt[1][2];                      // 0x60
    cLightHalo strip[1][2][0x100];      // 0x68
    char pad6068[0x6070 - 0x6068];
    sBW3478Blk blk[1][2];               // 0x6070
    char pad6490[0x649C - 0x6490];
};

// cLensFxMan's first virtual slots ([R] cLensFxMan_vtbl; [O] names, visualfx/lensfx.h).
struct sBW3478Fx : sBW3478Data {
    virtual void vf08();
    virtual void beginDrawFrame();
    virtual void endDrawFrame();
};

extern int cLensFxMan_mbDrawSun;
extern "C" void cSunHalo_Render(void* dst, void* src, int i);

/**
 * Draws one view's lens effects: the sun when enabled, then every on-screen light halo, between the manager's begin and
 * end draw calls.
 *
 * Calls cSunHalo_Render for the view's sun (+0x6070 + @p i * 0x210) when cLensFxMan_mbDrawSun is set, the manager's
 * virtual slot 2, cLightHalo_Render for each halo of view @p i with +0x2C set, then virtual slot 3. cLensFxMan_render calls it
 * after cLensFxMan_ProcessLens.
 *
 * @param selfv  the lens manager (this)
 * @param i  the view index
 */
extern "C" void cLensFxMan_DrawLens(cLensFxMan* selfv, int i)
{
#if RETAIL_VTABLES
    sBW3478Fx* self = (sBW3478Fx*)selfv;
#else
    // the host reads the manager through selfv's members below
#endif /* RETAIL_VTABLES */
    // The wake arrays have a leading bank dimension of one, indexed through a variable:
    // cLensFxMan_SampleLens keeps it as a zeroed register multiplied by 0x6000 at run time.
    int bank = 0;
    if (cLensFxMan_mbDrawSun != 0) {
#if RETAIL_VTABLES
        cSunHalo_Render(&self->blk[bank][i], self, i);
#else
        selfv->mSunHalo[bank][i].Render(&selfv->mViewInfo, i);
#endif /* RETAIL_VTABLES */
    }
#if RETAIL_VTABLES
    self->beginDrawFrame();
#else
    selfv->beginDrawFrame();
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
    for (int n = 0; n < self->cnt[bank][i]; n++) {
        if (self->strip[bank][i][n].mbOnScreen != 0) {
            cLightHalo_Render(&self->strip[bank][i][n], i);
        }
    }
#else
    for (int n = 0; n < selfv->mNumHalo[bank][i]; n++) {
        if (selfv->mLightHalo[bank][i][n].mbOnScreen != 0) {
            selfv->mLightHalo[bank][i][n].Render(i);
        }
    }
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
    self->endDrawFrame();
#else
    selfv->endDrawFrame();
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_beginDrawFrame);
#ifdef SKIP_ASM
struct sWakeRState {
    int f0;
    unsigned a0 : 2;
    unsigned a2 : 5;
    unsigned a7 : 15;
    unsigned a22 : 1;
    unsigned a23 : 9;
    unsigned b0 : 5;
    unsigned b5 : 5;
    unsigned b10 : 19;
    unsigned b29 : 3;
    int fC;
    int f10;
};

// The graphics manager by its retail offsets. The host's cGraphicsMan has its vptr at 0 (g++ 2.95 put it at 0x10D8),
// which moves every member up 4 bytes: hostVptr stands for it there.
struct sWakeRCtx {
#if !RETAIL_VTABLES
    void* hostVptr;
#endif /* RETAIL_VTABLES */
    char pad[0xE84];
    sWakeRState* top;
};
#if !RETAIL_VTABLES
typedef char check_sWakeRCtx_top[
    DECOMP_OFFSETOF(sWakeRCtx, top) == DECOMP_OFFSETOF(cGraphicsMan, m_pCurrentDrawState) ? 1 : -1];
#endif /* RETAIL_VTABLES */

extern char* cGraphicsMan_TheGraphicsMan_boardwakefx __asm__("cGraphicsMan_TheGraphicsMan");
extern sWakeRState sDrawState_s_defaultDrawState;

static inline void setA22_3578(sWakeRCtx* c, int v) { c->top->a22 = v; }
static inline void setA0_3578(sWakeRCtx* c, int v) { c->top->a0 = v; }
static inline void setB10_3578(sWakeRCtx* c, int v) { c->top->b10 = v; }
static inline void setA2_3578(sWakeRCtx* c, int v) { c->top->a2 = v; }
static inline void setB5_3578(sWakeRCtx* c, int v) { c->top->b5 = v; }

/**
 * Sets up the graphics state for drawing the lens flare effects.
 *
 * Pushes the graphics manager's draw-state stack, resets the new top to sDrawState_s_defaultDrawState and changes a few
 * of its blend, depth and test bit fields.
 */
void cLensFxMan::beginDrawFrame()
{
    sWakeRCtx* ctx = (sWakeRCtx*)cGraphicsMan_TheGraphicsMan_boardwakefx;
    ctx->top[1] = ctx->top[0];
    ctx->top++;
    *ctx->top = sDrawState_s_defaultDrawState;
    setA22_3578(ctx, 1);
    setA0_3578(ctx, 2);
    setB10_3578(ctx, 0);
    setA2_3578(ctx, 7);
    setB5_3578(ctx, 7);
}
#endif

//100%
INCLUDE_ASM("visualfx/lensfx", cLensFxMan_endDrawFrame);
#ifdef SKIP_ASM
/**
 * Restores the graphics state after the lens flare effects are drawn.
 *
 * Pops one 0x14-byte entry off the draw-state stack (GrMan->m_pCurrentDrawState).
 */
void cLensFxMan::endDrawFrame()
{
    GrMan->m_pCurrentDrawState--;
}
#endif
