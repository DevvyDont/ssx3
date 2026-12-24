#include "common.h"
#include "vu0.h"
#include "be/beintoption.h"
#include "util/consoleconfig.h"
#include "intersect/bxnash.h"
#include "main/game.h"
#include "ai/ai.h"
#include "world/instancerecord.h"
#include "render/occlusionman.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "main/crowdman2d.h"
#include "main/gamerender.h"
#include "sound/icepick/worldtriggermanager.h"
#include "sound/ssxaudio.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "scripter/ssxscriptengine.h"
#include "bx/bxstring.h"
#include "main/ssxapp.h"
#include "render/graphicsman.h"
#include "util/locale.h"
#include "world/patchrecord.h"
#include "visualfx/lensfx.h"
#include "main/streampause.h"
#include "camera/camera.h"      // cSimpleCamera: the host layout check of sCam_22B008
#include "main/loadscreens.h"
#include "object/skybox.h"
#include "render/font.h"
#include "fe/fereal.h"
#include "fe/debugfe.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "animation/rideranimbase.h"
#include "fe/bxloadindicator.h"
#include "main/crowdman3d.h"
#include "main/gameviewman.h"
#include "movie/mcoverlaymanager.h"
#include "object/multiparticle.h"
#include "render/garbageman.h"
#include "render/lightman.h"
#include "ui/uiengine.h"
#include "wscript/wscriptman.h"
#include "be/beintnewrace.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "fe/fepopupconfirm.h"
#include "render/bezierman.h"
#include "ui/uivector.h"
#include "visualfx/visualeffectsman.h"
#include "eeasm.h"
#include "minmax.h"
#include "render/ps2bezierman.h"
#include "visualfx/fog.h"
#include "render/playerlights.h" // tRGB (the screen clear colour)

#ifdef SKIP_ASM
extern "C" FrustumIntersector* __18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld(
        FrustumIntersector* self, cBXNash* nash, cOcclusionMan* occlusionMan, const tBoundBox* cameraBox,
        cWorld* world);
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/gamerender", cGame_render);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cSSXAudio_Update_2(void* snd, float dt, int a2) __asm__("cSSXAudio_Update");

struct sBox_22B008 {
    t4Vector min;
    t4Vector max;
};


// A game camera (cCamera) by cSimpleCamera's retail offsets: View, Near, Far and CamMat. The host's cSimpleCamera has
// its vptr at 0 (g++ 2.95 put it at 0x90), which moves these members up: hostVptr stands for it there.
struct sCam_22B008 {
#if !RETAIL_VTABLES
    void* hostVptr;
#endif /* RETAIL_VTABLES */
    float fov;              // 0x0
    float nearClip;         // 0x4
    float farClip;          // 0x8
    char pad_0xC[0x40 - 0xC];
    t4Matrix mat;        // 0x40
};
#if !RETAIL_VTABLES
typedef char check_sCam_22B008_fov[DECOMP_OFFSETOF(sCam_22B008, fov) == DECOMP_OFFSETOF(cSimpleCamera, View) ? 1 : -1];
typedef char check_sCam_22B008_far[DECOMP_OFFSETOF(sCam_22B008, farClip) == DECOMP_OFFSETOF(cSimpleCamera, Far) ? 1
                                                                                                                 : -1];
typedef char check_sCam_22B008_mat[DECOMP_OFFSETOF(sCam_22B008, mat) == DECOMP_OFFSETOF(cSimpleCamera, CamMat) ? 1
                                                                                                                : -1];
#endif /* RETAIL_VTABLES */

struct sViewMan_22B008 {
    unsigned int count;         // 0x0
    sCam_22B008* cams[3];       // 0x4
    unsigned int views;         // 0x10
    unsigned int cur;           // 0x14
    tRect rects[2];             // 0x18
};


struct sWorld_22B008 {
#ifdef HOST
    char data[sizeof(FrustumIntersector)]; // the host's is larger (gamerender.h, round GB1)
#else
    char data[0x81D0];
#endif /* HOST */
} __attribute__((aligned(16)));


// PORT: PS2-only VU0 inline asm (vector add).
static inline t4Vector operator+(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4Vector operator-(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector operator*(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// Grows the box to contain c.
static inline void Grow_22B008(sBox_22B008& b, const t4Vector& c)
{
    if (c.x < b.min.x)
        b.min.x = c.x;
    if (c.y < b.min.y)
        b.min.y = c.y;
    if (c.z < b.min.z)
        b.min.z = c.z;
    if (c.x > b.max.x)
        b.max.x = c.x;
    if (c.y > b.max.y)
        b.max.y = c.y;
    if (c.z > b.max.z)
        b.max.z = c.z;
}

static inline bool IsReady_22B008(cGame* self)
{
    self->ViewMan->updateStreamFocus();
    if (self->IsStreamPaused != 0) {
        return false;
    }
    if (self->ViewMan->isStreamReady() == 0) {
        self->IsStreamPaused = 1;
        self->m_bFlushStreamer = 1;
        return false;
    }
    return true;
}

/**
 * Draws one game frame: every camera view of the world, then the 2D overlays, UI and audio tick.
 *
 * Returns false when GrMan's slot 17 returns 0; returns true early while StreamPause (StreamFocusRender) holds the
 * frame, while the fade screen is fully faded (drawFade) or while a script plays (cGame_renderVideo draws the cut
 * scene).
 * Picks the frame's specular texture ids (mSpecTexID / mPatchSpecTexID) from the effect texture map, then for each
 * ViewMan view: sets the view, viewport (slot 24), camera matrix (slot 34) and projection (slot 25), draws the
 * SkyBox (cSkyBox::render) with a near plane of 1.0, then the real near / far planes and render states; builds the
 * world-space box of the view frustum's eight corners (each corner sum, camera position included, is scaled by the
 * near or far distance), gathers the visible world (FrustumIntersector::FrustumIntersector with BXNash, OcclusionMan
 * and World), and draws cGame_renderBuckets, CrowdMan2d, CrowdMan3d, MultiParticleMan, the AI (riders, slot 4),
 * models, fog volumes, light halos and patches. Then a 640x480 2D pass: DebugFont at 0.8 scale, MenuSys when active,
 * the UI engine and WScriptMan (unless cRenderToggles::m_DisableHUD), the script engine, LoadIndicator, GrMan slot 20,
 * the audio update for mUpdateTick / 60 seconds and the world triggers; clears mUpdateTick.
 *
 * @return false when GrMan's slot 17 returns 0, otherwise true
 */
bool cGame::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    GrMan->RenderFullScreenEffects(-1);
    {
        if (!StreamPause->StreamFocusRender(IsReady_22B008(this))) {
            return true;
        }
    }
    if (drawFade()) {
        return true;
    }
    if (ScriptEngine->mIsPlaying != 0) {
        cGame_renderVideo(this);
        return true;
    }
    PC_HOOK(game_render_views, this); // PC: the online wait's camera behind the local rider (pc/net/prerace.cpp)
    cGarbageMan::Update();
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->mSpecTexID = ps2GraphicsMan->_EffectTexMap[ps2GraphicsMan->m_SpecularTextureId[6]];
    ps2GraphicsMan->mPatchSpecTexID = ps2GraphicsMan->_EffectTexMap[ps2GraphicsMan->m_PatchSpecularTextureId[6]];
    LensFxMan->mNumViews = ((sViewMan_22B008*)ViewMan)->views;
    ps2GraphicsMan->cGraphicsMan::mNumViews = ((sViewMan_22B008*)ViewMan)->views;
    sWorld_22B008* world = 0;
    for (unsigned int i = 0; i < ((sViewMan_22B008*)ViewMan)->views; i++) {
        GrMan->mViewIndex = i;
        GrMan->ClearProjTextures();
        ((sViewMan_22B008*)ViewMan)->cur = i;
        sCam_22B008* cam = ((sViewMan_22B008*)ViewMan)->cams[((sViewMan_22B008*)ViewMan)->cur];
        GrMan->SetViewportWindow1(((sViewMan_22B008*)ViewMan)->rects[i], 1);
        GrMan->SetView1(cam->mat);
        GrMan->SetViewportPerspective(cam->fov, 1.0f, cam->farClip);
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFE7FFFFF) | 0x800000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFCFFFFF) | 0x300000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] = (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFF00FFF) | 0xD000;
        PC_HOOK(sky_view, this, i); // PC: a multi-rider world: the shown rider's sky (pc/net/freeride.cpp)
        PC_HOOK(view_sections, this, i); // PC: a multi-rider world: its rider's sections drawn (pc/net/freeride.cpp)
        SkyBox->render();
        GrMan->SetViewportPerspective(cam->fov, cam->nearClip, cam->farClip);
        GrMan->RenderFullScreenEffects(i);
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x80;
        short* texSlot = &GrMan->m_pCurrentDrawState->m_textureState.m_texid[1];
        *texSlot = GrMan->getEffectTexMap(GrMan->m_SpecularTextureId[6]);
        GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0xF80) | 0x380;
        GrMan->m_pCurrentDrawState->m_bitGroups[0] |= 0x30;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFE7FFFFF) | 0x800000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFCFFFFF) | 0x300000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] = (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFF00FFF) | 0xD000;
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x80;
        sBox_22B008 box;
        t4Matrix view = GrMan->GetNetMatrix();
        float nearClip = cam->nearClip;
        float farClip = cam->farClip;
        t4Matrix inv;
        Mat4CopySetReorderVolatile(&inv, &view);
        t4mat_invert(&inv);
        t4Matrix invView = inv;
        sBox_22B008& bounds = box;
        const t4Vector& right = invView.row[0];
        const t4Vector& up = invView.row[1];
        const t4Vector& front = invView.row[2];
        const t4Vector& pos = invView.row[3];
        t4Vector corner;
        corner = (pos - front + right + up) * nearClip;
        corner.w = 1.0f;
        bounds.min = corner;
        bounds.max = corner;
        corner = (pos - front + right - up) * nearClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos - front - right + up) * nearClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos - front - right - up) * nearClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front - right - up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front - right + up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front + right - up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front + right + up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        sWorld_22B008 worldData;
        world = &worldData;
        // sBox_22B008 has tBoundBox's layout (MinPoint, MaxPoint)
        __18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld(
                (FrustumIntersector*)world, BXNash, OcclusionMan, (const tBoundBox*)&box, World);
        renderBuckets();
        CrowdMan2d->renderMarkers();
        CrowdMan3d->render();
        MultiParticleMan->render();
        PC_HOOK(track_particles_render, this); // PC: an imported track's Tricky emitters (pc/tracks/particles.cpp)
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x80;
        AI->render();
        renderModels((FrustumIntersector*)world);
        PC_HOOK(track_models_render, this, i);  // PC: SSX (2000)'s crowd stands (pc/tracks/ogcrowds.cpp)
        renderFogVolumes(*(FrustumIntersector*)world);
        renderLightHalos(*(FrustumIntersector*)world, i);
        PC_HOOK(track_lens_render, this, i);    // PC: an imported track's Tricky light lens effect (pc/tracks/lens.cpp)
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x40;
        renderPatches(*(FrustumIntersector*)world);
        PC_HOOK(view_sections_end, this, i); // PC: the sections view_sections hid, back (pc/net/freeride.cpp)
    }
    {
        GrMan->SetViewportWindow(0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
    }
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
    GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x300;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 0x14;
    cFont* hud = DebugFont;
    hud->Scale.x = hud->BaseScale.x * 0.8f;
    hud->Scale.y = hud->BaseScale.y * 0.8f;
    DebugFont->ShadowOffset = t2Vector(2.0f, 2.0f);
    DebugFont->Color = tARGB(1.0f, 0.8f, 0.8f, 0.0f);
    if (MenuSys->isActive() != 0) {
        MenuSys->render();
        DebugFont->ShadowOffset = t2Vector(2.0f, 2.0f);
        DebugFont->Color = tARGB(1.0f, 0.8f, 0.8f, 0.0f);
    }
    *GrMan->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x300;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 0x14;
    DebugFont->ShadowOffset = t2Vector(2.0f, 2.0f);
    DebugFont->Color = tARGB(1.0f, 0.8f, 0.8f, 0.0f);
    if (cRenderToggles::m_DisableHUD == 0) {
        DebugFont->ShadowOffset = t2Vector(0.0f, 0.0f);
        UI->render2D();
        WScriptMan->render();
    }
    ScriptEngine->Render();
    LoadIndicator->Render();
    PC_HOOK(game_render_top, this); // PC: the online pre-race's fades and its waiting text (pc/net/prerace.cpp)
    PC_HOOK(track_clear_colour, this); // PC: an imported track's sky clear colour (pc/tracks/sky.cpp)
    GrMan->DrawFrame();
    cSSXAudio_Update_2(gSSXAudio, (float)mUpdateTick * (1.0f / 60.0f), 1);
    gWorldTriggerManager->Update();
    mUpdateTick = 0;
    return true;
}
#endif

//100%
INCLUDE_ASM("main/gamerender", cGame_renderModels);
#ifdef SKIP_ASM
static inline int curLayer_C078(cPS2GraphicsMan* c)
{
    return c->_EffectTexMap[c->m_SpecularTextureId[6]];
}

/**
 * Draws the models found visible by the world's frustum query, the second list with render flag 0x20 added.
 *
 * Sets the draw-state layer and blend bits first; the flags passed to GrMan's model draw (vtable slot 0x60)
 * are
 * 0xC00, or 0x400 with two or more views.
 *
 * @param world  the frustum query results (On Tour const FrustumIntersector& fi)
 */
void cGame::renderModels(FrustumIntersector* world)
{
    *(GrMan->m_pCurrentDrawState->m_textureState.m_texid + 1) = curLayer_C078(GrMan);
    cPS2GraphicsMan* ctx = GrMan;
    (ctx->m_pCurrentDrawState)->m_bitGroups[1] = (((int)(ctx->m_pCurrentDrawState)->m_bitGroups[1]) & ~0xF80) | 0x880;
    (*(int*)&(ctx->m_pCurrentDrawState)->m_bitGroups[0]) |= 0x30;
    int flag = 0xC00;
    if (ViewMan->m_uiNumView >= 2) {
        flag = 0x400;
    }
    int n = world->numinstancesinside;
    tInstanceRecord** items = world->instancesinside;
    for (int i = 0; i < n; i++) {
        GrMan->RenderModel(items[i], 0, 0, flag);
    }
    int secondCount = world->numinstancescrossing;
    items = world->instancescrossing;
    for (int i = 0; i < secondCount; i++) {
        GrMan->RenderModel(items[i], 0, 0, flag | 0x20);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamerender", patchLodContext_begin);
#ifdef SKIP_ASM
struct sVec_C1B0 {
    float x, y, z, w;
    sVec_C1B0() {}
    sVec_C1B0(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

struct sMat_C1B0 {
    float m[4][4];
};

struct sRenderCam_C1B0 {
    cBezierMan* cam;    // 0x0
    char pad4[0xC];
    sVec_C1B0 pos;      // 0x10
    float k;            // 0x20
    float c;            // 0x24
    float n;            // 0x28
    float f;            // 0x2C
};

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sVec_C1B0 Scale_C1B0(const sVec_C1B0& v, float s)
{
#if EE_INLINE_ASM
    sVec_C1B0 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    return sVec_C1B0(v.x * s, v.y * s, v.z * s, v.w * s);
#endif /* EE_INLINE_ASM */
}

static inline sMat_C1B0* viewMat_C1B0()
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    return (sMat_C1B0*)ps2GraphicsMan->GetView();
}

// PORT: the unit declares patchLodContext_begin as void(void*); the body returns self, bound by asm label.
sRenderCam_C1B0* patchLodContext_begin_impl(sRenderCam_C1B0* self) __asm__("patchLodContext_begin");

/**
 * Sets up the 0x30-byte context cGame_renderPatches uses to draw terrain patches, and starts a patch batch.
 *
 * Stores cBezierMan_TheBezierMan at +0x0; computes the eye position (+0x10) from GrMan's view matrix (vtable slot 35):
 * the negated translation row, multiplied by the matrix, with w = 1. Sets the level range n = 1 (+0x28) and f = 3
 * (+0x2C), reads two distances from the bezier manager (GetNearLOD / GetFarLOD), and stores k (+0x20) and c (+0x24)
 * so that c + k * d maps a summed squared distance d of 2 * near^2 to f and 2 * far^2 to n. Finally calls the bezier
 * manager's ClearPatches.
 *
 * @return @p self
 */
sRenderCam_C1B0* patchLodContext_begin_impl(sRenderCam_C1B0* self)
{
    self->cam = cBezierMan_TheBezierMan;
    self->pos = Scale_C1B0(sVec_C1B0(*(sVec_C1B0*)viewMat_C1B0()->m[3]), -1.0f);
    sMat_C1B0* viewMatrix = viewMat_C1B0();
    self->pos = sVec_C1B0(self->pos.x * viewMatrix->m[0][0] + self->pos.y * viewMatrix->m[0][1] + self->pos.z * viewMatrix->m[0][2] + self->pos.w * viewMatrix->m[0][3],
                          self->pos.x * viewMatrix->m[1][0] + self->pos.y * viewMatrix->m[1][1] + self->pos.z * viewMatrix->m[1][2] + self->pos.w * viewMatrix->m[1][3],
                          self->pos.x * viewMatrix->m[2][0] + self->pos.y * viewMatrix->m[2][1] + self->pos.z * viewMatrix->m[2][2] + self->pos.w * viewMatrix->m[2][3],
                          self->pos.x * viewMatrix->m[3][0] + self->pos.y * viewMatrix->m[3][1] + self->pos.z * viewMatrix->m[3][2] + self->pos.w * viewMatrix->m[3][3]);
    self->n = 1.0f;
    self->f = 3.0f;
    self->pos.w = 1.0f;
    float nearLod = self->cam->GetNearLOD();
    float farLod = self->cam->GetFarLOD();
    nearLod = nearLod * nearLod * 2.0f;
    farLod = farLod * farLod * 2.0f;
    self->k = (self->n - self->f) / (farLod - nearLod);
    self->c = self->f - self->k * nearLod;
    self->cam->ClearPatches();
    return self;
}
#endif

//100%
INCLUDE_ASM("main/gamerender", patchLodContext_end);
#ifdef SKIP_ASM
/**
 * Ends a patch-render context: calls DrawPatches on its bezier manager (+0x0), then frees the context when bit 0
 * of @p flags is set.
 *
 * cGame_renderPatches calls it with flags 2 on its stack context after drawing.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the context
 */
extern "C" void patchLodContext_end(void* self, int flags)
{
    cBezierMan* bezierMan = *(cBezierMan**)self;
    bezierMan->DrawPatches();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamerender", patchLodContext_submitPatch);
#ifdef SKIP_ASM
// NOTE: patchLodContext_fogLevelTable is a 4-byte const fog table ({4, 4, 6, 8}) in small data. It must be const: its loads then don't
// conflict with the stack stores of ids[], so the scheduler places the ids[0] store before them as retail does.
extern const unsigned char patchLodContext_fogLevelTable[4];

struct sRenderCam_C410 {
    cBezierMan* cam;    // 0x0
    char pad4[0xC];
    float px, py, pz, pw;   // 0x10
    float k;            // 0x20
    float c;            // 0x24
    float n;            // 0x28
    float f;            // 0x2C
};
struct sPatch_C410 {
    char pad0[0x170];
    t3Vector v[4];    // 0x170
    short m_sTextures[2];   // 0x1A0 tPatchRecord::m_sTextures (world/patchrecord.h)
};

static inline float clamp_C410(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

// PORT: the unit declares patchLodContext_submitPatch(void*, int, int) for its callers; this definition takes the
// patch as a typed pointer, so it binds to the same symbol through an asm label.
extern "C" void patchLodContext_submitPatch_impl(void* vctx, sPatch_C410* patch, int flag) __asm__("patchLodContext_submitPatch");
/**
 * Submits one terrain patch to the bezier manager with a level per edge, from the eye's distance to its corners.
 *
 * Takes the squared distances from the context's eye position to the patch's four corners (+0x170, 12 bytes each), sums
 * them per edge (corners 0-1, 2-3, 0-2, 1-3), maps each sum to c + k * sum clamped to [n, f] (the values patchLodContext_begin
 * set up), and converts each level to a byte through the table patchLodContext_fogLevelTable ({4, 4, 6, 8}). Then calls the 4-argument
 * AddPatch of the context's bezier manager with the patch, the four bytes, the patch's two ids (+0x1A0, +0x1A2, as
 * ints) and @p flag.
 * cGame_renderPatches calls it for each patch of its two lists, with flag 0 and 1.
 *
 * @param vctx  the patch-render context (patchLodContext_begin)
 * @param patch  the terrain patch
 * @param flag  the list pass (0 or 1), passed on to the bezier manager
 */
void patchLodContext_submitPatch_impl(void* vctx, sPatch_C410* patch, int flag)
{
    sRenderCam_C410* ctx = (sRenderCam_C410*)vctx;
    float lo = ctx->n;
    float dx, dy, dz;
    dx = ctx->px - patch->v[0].x;
    dy = ctx->py - patch->v[0].y;
    dz = ctx->pz - patch->v[0].z;
    float corner0DistSq = dx * dx + dy * dy + dz * dz;
    dx = ctx->px - patch->v[1].x;
    dy = ctx->py - patch->v[1].y;
    dz = ctx->pz - patch->v[1].z;
    float corner1DistSq = dx * dx + dy * dy + dz * dz;
    dx = ctx->px - patch->v[2].x;
    dy = ctx->py - patch->v[2].y;
    dz = ctx->pz - patch->v[2].z;
    float corner2DistSq = dx * dx + dy * dy + dz * dz;
    dx = ctx->px - patch->v[3].x;
    dy = ctx->py - patch->v[3].y;
    dz = ctx->pz - patch->v[3].z;
    float corner3DistSq = dx * dx + dy * dy + dz * dz;
    float level01 = ctx->c + ctx->k * (corner0DistSq + corner1DistSq);
    float level23 = ctx->c + ctx->k * (corner2DistSq + corner3DistSq);
    float level02 = ctx->c + ctx->k * (corner0DistSq + corner2DistSq);
    float level13 = ctx->c + ctx->k * (corner1DistSq + corner3DistSq);
    float hi = ctx->f;
    level01 = clamp_C410(level01, lo, hi);
    level23 = clamp_C410(level23, lo, hi);
    level02 = clamp_C410(level02, lo, hi);
    level13 = clamp_C410(level13, lo, hi);
    unsigned char fog[4];
    int ids[2];
    unsigned char detail01 = patchLodContext_fogLevelTable[(int)level01];
    unsigned char detail23 = patchLodContext_fogLevelTable[(int)level23];
    unsigned char detail02 = patchLodContext_fogLevelTable[(int)level02];
    unsigned char detail13 = patchLodContext_fogLevelTable[(int)level13];
    fog[0] = detail01;
    fog[1] = detail23;
    fog[2] = detail02;
    fog[3] = detail13;
    ids[0] = patch->m_sTextures[0];
    ids[1] = patch->m_sTextures[1];
    ctx->cam->AddPatch((tPatchRecord*)patch, fog, ids, flag);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/gamerender", cGame_renderPatches);
#ifdef SKIP_ASM
extern "C" void patchLodContext_begin(void* ctx);
extern "C" void patchLodContext_submitPatch(void* ctx, int patch, int flag);
extern "C" void patchLodContext_end(void* self, int flags);


/**
 * Draws the visible terrain patches of the frustum query (two lists, passes 0 and 1), then flushes the patch
 * batch.
 *
 * With no second view (ViewMan + 0x14 is 0) it also calls cBezierMan_TheBezierMan's UpdatePatchesCache before the
 * flush.
 *
 * @param world  the frustum query results (On Tour const FrustumIntersector& fi)
 */
void cGame::renderPatches(const FrustumIntersector& world)
{
    char ctx[0x30];
    patchLodContext_begin(ctx);
    int n = world.numpatchesinside;
    int* items = (int*)(&world.patchesinside[0]);
    for (int i = 0; i < n; i++) {
        patchLodContext_submitPatch(ctx, items[i], 0);
    }
    n = world.numpatchescrossing;
    items = (int*)(&world.patchescrossing[0]);
    for (int i = 0; i < n; i++) {
        patchLodContext_submitPatch(ctx, items[i], 1);
    }
    if ((int)ViewMan->m_uiCurrentView == 0) {
        cBezierMan_TheBezierMan->UpdatePatchesCache();
    }
    patchLodContext_end(ctx, 2);
}
#endif

//100%
INCLUDE_ASM("main/gamerender", cGame_renderFogVolumes);
#ifdef SKIP_ASM
/**
 * Hands the frustum query's two fog-volume lists (types 0 and 2) to the fog manager, then draws them.
 *
 * @param world  the frustum query results (On Tour const FrustumIntersector& fi)
 */
void cGame::renderFogVolumes(const FrustumIntersector& world)
{
    void* fog = (char*)&world.fogvolumesinside[0];
    int n = world.numfogvolumesinside;
    if (n != 0) {
        FogMan->addFogInstance(fog, n, 0);
    }
    fog = (char*)&world.fogvolumescrossing[0];
    n = world.numfogvolumescrossing;
    if (n != 0) {
        FogMan->addFogInstance(fog, n, 2);
    }
    FogMan->render();
}
#endif

//100%
INCLUDE_ASM("main/gamerender", cGame_renderLightHalos);
#ifdef SKIP_ASM
/**
 * Draws the light halos of the frustum query's two light lists (types 0 and 2) for one view through the
 * lens-FX manager.
 *
 * @param world  the frustum query results (On Tour const FrustumIntersector& fi)
 * @param ViewID  the view being drawn
 */
void cGame::renderLightHalos(const FrustumIntersector& world, int ViewID)
{
    LensFxMan->mbLocked = 1;
    LensFxMan->Reset(ViewID);
    void* halos = (char*)&world.lighthalosinside[0];
    int n = world.numlighthalosinside;
    if (n != 0) {
        LensFxMan->AddLightHalos((tHaloRecord**)halos, n, 0, ViewID);
    }
    halos = (char*)&world.lighthaloscrossing[0];
    n = world.numlighthaloscrossing;
    if (n != 0) {
        LensFxMan->AddLightHalos((tHaloRecord**)halos, n, 2, ViewID);
    }
    LensFxMan->render(ViewID);
    LensFxMan->mbLocked = 0;
}
#endif

// Declared again in the block below; this first declaration gives the host the retail name.
void cSSXScriptEngine_Render(void* p) __asm__("cSSXScriptEngine_Render__FPv");

//100%
INCLUDE_ASM("main/gamerender", cGame_renderVideo);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the save / zero / restore of cDepthFog_m_Enable through a pointer local `p` (keeps the store ahead of the
// GrMan reload); plain form 97.20%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
struct sV2_C830 {
    float x, y;
    sV2_C830() {}
    sV2_C830(const float& ax, const float& ay) : x(ax), y(ay) {}
};
struct sV3_C830 {
    float x, y, z;
    sV3_C830(const float& ax, const float& ay, const float& az) : x(ax), y(ay), z(az) {}
};
struct sVec4_C830 {
    float x, y, z, w;
    sVec4_C830() {}
    sVec4_C830(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
};


class cGfx_C830 {
public:
    char pad0[0x24];
    int cur;
    char pad28[0xE84 - 0x28];
    sDrawState* stateTop;
    char padE88[0xF50 - 0xE88];
    int layer[(0x10D8 - 0xF50) / 4];
    int GetLayer() { return layer[cur]; }
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3();
    virtual void v4(); virtual void v5(); virtual void v6(); virtual void v7();
    virtual void v8();
    virtual unsigned int GetScreenWidth();
    virtual unsigned int GetScreenHeight();
    virtual void v11(); virtual void v12(); virtual void v13();
    virtual void SetScreenClearColour(const sV3_C830&);
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18();
    virtual void DrawFrame();
    virtual void PushViewport();
    virtual void PopViewport();
    virtual void SetViewportWindow(float, float, float, float, int);
    virtual void SetViewportWindow1(void*, int);
    virtual void SetViewportPerspective(float, float, float);
    virtual void SetViewportOrthographic(float, float, float, float, int, int, float, float);
    virtual void v26(); virtual void v27(); virtual void v28(); virtual void v29();
    virtual void PushView();
    virtual void PopView();
    virtual void v32();
    virtual void SetView(void*);
};


static inline void SetBits_C830(int* p, int mask, int bits) { *p = (*p & ~mask) | bits; }

static inline void Set1_C830(cGfx_C830* g, int mask, int shift, int v)
{
    g->stateTop->m_bitGroups[1] = (((int)g->stateTop->m_bitGroups[1]) & ~mask) | ((v << shift) & mask);
}

static inline void Set2_C830(cGfx_C830* g, int mask, int shift, int v)
{
    g->stateTop->m_bitGroups[2] = (((int)g->stateTop->m_bitGroups[2]) & ~mask) | ((v << shift) & mask);
}

#if !RETAIL_VTABLES
// Host: sets a bit field of word @p word of GrMan's current draw state, through cGraphicsMan's own member.
static inline void setDrawStateBits(cPS2GraphicsMan* graphicsMan, int word, int mask, int shift, int value)
{
    sDrawState* state = graphicsMan->m_pCurrentDrawState;
    state->m_bitGroups[word] = (state->m_bitGroups[word] & ~mask) | ((value << shift) & mask);
}
#endif /* !RETAIL_VTABLES */

struct sView_C830 {
    float x, y, w, h;
};

struct sViews_C830 {
    int f0;
    cCamera* cams[3];
    unsigned int count;
    int cur;
    sView_C830 views[1];
};

struct sFont_C830 {
    char pad0[0x28];
    sV2_C830 scale;     // 0x28
    float f30;          // 0x30
    float f34;          // 0x34
    float f38;          // 0x38
    float f3C;          // 0x3C
    sVec4_C830 color;   // 0x40
    void SetScale(float sx, float sy) { f38 = f30 * sx; f3C = f34 * sy; }
};


extern char gBucketMan[4];
extern t4Matrix t4mat_Identity;
extern int cDepthFog_m_Enable;
extern "C" void cBucketMan_renderBucket(void* self, int index);
void cSSXScriptEngine_Render(void* p);
extern "C" void cUIEngine_render2D(void* p);
extern "C" void cBXLoadIndicator_Render(void* p);
extern "C" int cMenuSys_isActive(void* p);
extern "C" void cMenuSys_render(void* p);
// The retail callers also pass a flag in the integer register after self; cSSXAudio::Update(float dt) does not read
// it. The host passes the frame time where the definition reads it.
#ifdef HOST
extern "C" void cSSXAudio_Update(void* self, float dt);
static inline void cSSXAudio_Update(void* self, int flag, float dt) { cSSXAudio_Update(self, dt); }
#else
extern "C" void cSSXAudio_Update(void* self, int a, float dt);
#endif /* HOST */
extern "C" void cWorldTriggerManager_Update(void* p);

/**
 * Finishes a game frame: draws each view's bucket 3, then the full-screen 2D overlays, and runs the per-frame audio and
 * trigger updates.
 *
 * For each view of ViewMan (+0x84, count at +0x10) it selects the view, sets GrMan's viewport (slot 23) and camera
 * position (slot 24), loads the camera's matrix, sets the layer and several GS state bits, and calls
 * cBucketMan_renderBucket(gBucketMan, 3). Then it resets the viewport to the full screen (slot 22 with GrMan's width
 * and height, then SetViewportOrthographic 640x480), loads t4mat_Identity, sets the debug font (+0x24) to scale 0.8, size 2 and
 * colour (1, 0.8, 0.8, 0), and draws the script engine (cSSXScriptEngine_Render(ScriptEngine)), the UI (cUIEngine_render2D on +0x48),
 * the load indicator (cBXLoadIndicator_Render on +0x94) and, when cMenuSys_isActive, the debug menu system (cMenuSys_render on
 * +0xA4). It calls GrMan slot 14 with a zero vector and slot 19 with cDepthFog_m_Enable cleared for the call, then
 * advances the audio by mUpdateTick / 60 seconds (cSSXAudio_Update(gSSXAudio, 1, ..)), runs
 * cWorldTriggerManager_Update(gWorldTriggerManager) and zeroes mUpdateTick (+0xAC). cGame_render calls it at the end of each of its
 * three render paths.
 */
extern "C" void cGame_renderVideo(cGame* self)
{
    unsigned int i = 0;
    if (((sViews_C830*)self->ViewMan)->count != 0) {
    do {
        ((sViews_C830*)self->ViewMan)->cur = i;
        cCamera* cam = ((sViews_C830*)self->ViewMan)->cams[((sViews_C830*)self->ViewMan)->cur];
#if RETAIL_VTABLES
        ((cGfx_C830*)GrMan)->SetViewportWindow1(&((sViews_C830*)self->ViewMan)->views[i], 1);
        ((cGfx_C830*)GrMan)->SetViewportPerspective(cam->View, cam->Near, cam->Far);
        ((cGfx_C830*)GrMan)->SetView(((char*)&cam->CamMat));
#else
        GrMan->SetViewportWindow1(self->ViewMan->m_ViewRect[i], 1);
        GrMan->SetViewportPerspective(cam->View, cam->Near, cam->Far);
        GrMan->SetView1(cam->CamMat);
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
        *(short*)((char*)((cGfx_C830*)GrMan)->stateTop + 0x12) = ((cGfx_C830*)GrMan)->GetLayer();
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        Set1_C830((cGfx_C830*)ps2GraphicsMan, 0xF80, 7, 7);
        SetBits_C830(&(*(int*)&((cGfx_C830*)ps2GraphicsMan)->stateTop->m_bitGroups[0]), 0x30, 0x30);
        Set1_C830((cGfx_C830*)ps2GraphicsMan, 0x1800000, 23, 1);
        SetBits_C830(&(*(int*)&((cGfx_C830*)ps2GraphicsMan)->stateTop->m_bitGroups[1]), 0x300000, 0x300000);
        Set1_C830((cGfx_C830*)ps2GraphicsMan, 0xFF000, 12, 13);
        Set2_C830((cGfx_C830*)ps2GraphicsMan, 0x3E0, 5, 4);
#else
        GrMan->m_pCurrentDrawState->m_textureState.m_texid[1] = GrMan->_EffectTexMap[GrMan->m_SpecularTextureId[6]];
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        setDrawStateBits(ps2GraphicsMan, 1, 0xF80, 7, 7);
        ps2GraphicsMan->m_pCurrentDrawState->m_bitGroups[0] |= 0x30;
        setDrawStateBits(ps2GraphicsMan, 1, 0x1800000, 23, 1);
        ps2GraphicsMan->m_pCurrentDrawState->m_bitGroups[1] |= 0x300000;
        setDrawStateBits(ps2GraphicsMan, 1, 0xFF000, 12, 13);
        setDrawStateBits(ps2GraphicsMan, 2, 0x3E0, 5, 4);
#endif /* RETAIL_VTABLES */
        cBucketMan_renderBucket(gBucketMan, 3);
        i++;
    } while (i < ((sViews_C830*)self->ViewMan)->count);
    }
#if RETAIL_VTABLES
    ((cGfx_C830*)GrMan)->SetViewportWindow(0.0f, 0.0f, (float)((cGfx_C830*)GrMan)->GetScreenWidth(),
                                           (float)((cGfx_C830*)GrMan)->GetScreenHeight(), 1);
    ((cGfx_C830*)GrMan)->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0, 0, 0.0f, 1.0f);
    ((cGfx_C830*)GrMan)->SetView(&t4mat_Identity);
#else
    GrMan->SetViewportWindow(0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
#endif /* RETAIL_VTABLES */
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
#if RETAIL_VTABLES
    Set2_C830((cGfx_C830*)ps2GraphicsMan, 0x3E0, 5, 0x18);
    Set1_C830((cGfx_C830*)ps2GraphicsMan, 0x7C, 2, 5);
#else
    setDrawStateBits(ps2GraphicsMan, 2, 0x3E0, 5, 24);
    setDrawStateBits(ps2GraphicsMan, 1, 0x7C, 2, 5);
#endif /* RETAIL_VTABLES */
    ((sFont_C830*)self->DebugFont)->SetScale(0.8f, 0.8f);
    ((sFont_C830*)self->DebugFont)->scale = sV2_C830(2.0f, 2.0f);
    ((sFont_C830*)self->DebugFont)->color = sVec4_C830(1.0f, 0.8f, 0.8f, 0.0f);
    cSSXScriptEngine_Render(ScriptEngine);
    cUIEngine_render2D(((void*)self->UI));
    cBXLoadIndicator_Render(((void*)self->LoadIndicator));
    if (cMenuSys_isActive(((void*)self->MenuSys)) != 0) {
        cMenuSys_render(((void*)self->MenuSys));
        ((sFont_C830*)self->DebugFont)->scale = sV2_C830(2.0f, 2.0f);
        ((sFont_C830*)self->DebugFont)->color = sVec4_C830(1.0f, 0.8f, 0.8f, 0.0f);
    }
#if RETAIL_VTABLES
    ((cGfx_C830*)GrMan)->SetScreenClearColour(sV3_C830(0.0f, 0.0f, 0.0f));
#else
    const tRGB black = { 0.0f, 0.0f, 0.0f };
    GrMan->SetScreenClearColour(black);
#endif /* RETAIL_VTABLES */
    PC_HOOK(track_clear_colour, self); // PC: an imported track's sky clear colour (pc/tracks/sky.cpp)
    // Storing through a pointer keeps the store ahead of the reload of GrMan.
    int* depthFogEnable = &cDepthFog_m_Enable;
    int saved = *depthFogEnable;
    *depthFogEnable = 0;
#if RETAIL_VTABLES
    ((cGfx_C830*)GrMan)->DrawFrame();
#else
    GrMan->DrawFrame();
#endif /* RETAIL_VTABLES */
    *depthFogEnable = saved;
    cSSXAudio_Update(gSSXAudio, 1, (float)self->mUpdateTick * (1.0f / 60.0f));
    cWorldTriggerManager_Update(gWorldTriggerManager);
    self->mUpdateTick = 0;
}
#endif
