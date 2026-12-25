#include "common.h"
#include "vu0.h"
#include "vtable.h"
#include "main/gamerender.h"
#include "sound/icepick/worldtriggermanager.h"
#include "world/patchrecord.h"
#include "visualfx/lensfx.h"
#include "main/streampause.h"
#include "object/skybox.h"
#include "render/font.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "fe/bxloadindicator.h"
#include "render/garbageman.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "minmax.h"
#include "render/ps2bezierman.h"
#include "visualfx/fog.h"
#include "visualfx/renderstateman.h"
#include "render/playerlights.h" // tRGB (the screen clear colour)
#include "main/updaterate.h"
#ifdef SKIP_ASM
#include "game.inl"
#endif

//100%
INCLUDE_ASM("main/gamerender", render__5cGame);
#ifdef SKIP_ASM
/**
 * Draws one picture: each view's sky and world, and over them the debug font, the menus, the HUD and the scripts.
 * @return false when the last picture is still being drawn and this one has to wait
 */
bool cGame::render()
{
    if (!GrMan->IsRenderReady())
        return false;
    GrMan->RenderFullScreenEffects(-1);
    if (!StreamPause->StreamFocusRender(updateStreamFocus()))
        return true;
    if (drawFade())
        return true;
    if (ScriptEngine->mIsPlaying) {
        renderVideo();
        return true;
    }
    PC_HOOK(game_render_views, this); // PC: the online wait's camera behind the local rider (pc/net/prerace.cpp)
    cGarbageMan::Update();
    cPS2GraphicsMan* ps2gm = GrMan;
    ps2gm->SetSpecID(ps2gm->getEffectTexMap(ps2gm->getSpecularTextureId(eRSCamera0)));
    ps2gm->SetPatchSpecID(ps2gm->getEffectTexMap(ps2gm->getPatchSpecularTextureId(eRSCamera0)));
    LensFxMan->mNumViews = ViewMan->getNumView();
    ps2gm->SetNumViews(ViewMan->getNumView());
    FrustumIntersector* frustumItems = 0;
    for (unsigned int i = 0; i < ViewMan->getNumView(); i++) {
        GrMan->SetViewIndex(i);
        GrMan->ClearProjTextures();
        ViewMan->setCurrentViewNum(i);
        cCamera* cam = ViewMan->getCurrentView();
        GrMan->SetViewportWindow1(ViewMan->getViewRect(i), 1);
        GrMan->SetView1(cam->CamMat);
        GrMan->SetViewportPerspective(cam->View, 1.0f, cam->Far); // the sky begins right at the lens
        GrMan->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 13);
        PC_HOOK(sky_view, this, i); // PC: a multi-rider world: the shown rider's sky (pc/net/freeride.cpp)
        PC_HOOK(view_sections, this, i); // PC: a multi-rider world: its rider's sections drawn (pc/net/freeride.cpp)
        SkyBox->render();
        GrMan->SetViewportPerspective(cam->View, cam->Near, cam->Far);
        GrMan->RenderFullScreenEffects(i);
        GrMan->SetDrawLayer(GM_DRAWLAYER_GAME);
        GrMan->SetTexture(GrMan->getEffectTexMap(GrMan->getSpecularTextureId(eRSCamera0)), 1);
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 1);
        GrMan->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
        GrMan->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 13);
        GrMan->SetDrawLayer(GM_DRAWLAYER_GAME);
        tBoundBox camerabox;
        // The box around all that the camera sees: the corners of its near and its far plane.
        t4Matrix view = GrMan->GetNetMatrix();
        float nearClip = cam->Near;
        float farClip = cam->Far;
        t4Matrix inverse;
        Mat4CopySetReorderVolatile(&inverse, &view);
        t4mat_invert(&inverse);
        t4Matrix axes = inverse;
        tBoundBox& box = camerabox;
        const t4Vector& x = axes.getXAxis();
        const t4Vector& y = axes.getYAxis();
        const t4Vector& z = axes.getZAxis();
        const t4Vector& offset = axes.getOffset();
        t4Vector corner;
        corner = (offset - z + x + y) * nearClip;
        corner.w = 1.0f;
        box.MinPoint = corner;
        box.MaxPoint = corner;
        corner = (offset - z + x - y) * nearClip;
        corner.w = 1.0f;
        box.add(corner);
        corner = (offset - z - x + y) * nearClip;
        corner.w = 1.0f;
        box.add(corner);
        corner = (offset - z - x - y) * nearClip;
        corner.w = 1.0f;
        box.add(corner);
        corner = (offset + z - x - y) * farClip;
        corner.w = 1.0f;
        box.add(corner);
        corner = (offset + z - x + y) * farClip;
        corner.w = 1.0f;
        box.add(corner);
        corner = (offset + z + x - y) * farClip;
        corner.w = 1.0f;
        box.add(corner);
        corner = (offset + z + x + y) * farClip;
        corner.w = 1.0f;
        box.add(corner);

        // Built in place and reached through a pointer from outside the loop: a plain local gives other registers.
        char space[sizeof(FrustumIntersector)] __attribute__((aligned(16)));
        frustumItems = (FrustumIntersector*)space;
        new (frustumItems) FrustumIntersector(BXNash, OcclusionMan, &camerabox, World);
        renderBuckets();
        CrowdMan2d->renderMarkers();
        CrowdMan3d->render();
        MultiParticleMan->render();
        PC_HOOK(track_particles_render, this); // PC: an imported track's Tricky emitters (pc/tracks/particles.cpp)
        GrMan->SetDrawLayer(GM_DRAWLAYER_GAME);
        AI->render();
        renderModels(*frustumItems);
        PC_HOOK(track_models_render, this, i);  // PC: SSX (2000)'s crowd stands (pc/tracks/ogcrowds.cpp)
        renderFogVolumes(*frustumItems);
        renderLightHalos(*frustumItems, i);
        PC_HOOK(track_lens_render, this, i);    // PC: an imported track's Tricky light lens effect (pc/tracks/lens.cpp)
        GrMan->SetDrawLayer(GM_DRAWLAYER_TRACK);
        renderPatches(*frustumItems);
        PC_HOOK(view_sections_end, this, i); // PC: the sections view_sections hid, back (pc/net/freeride.cpp)
    }

    GrMan->SetViewportWindow(0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
    GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY15);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    DebugFont->setScale(0.8f, 0.8f);
    DebugFont->setShadowOffset(t2Vector(2.0f, 2.0f));
    DebugFont->setColor(tARGB(1.0f, 0.8f, 0.8f, 0.0f));
    if (MenuSys->isActive()) {
        MenuSys->render();
        DebugFont->setShadowOffset(t2Vector(2.0f, 2.0f));
        DebugFont->setColor(tARGB(1.0f, 0.8f, 0.8f, 0.0f));
    }
    GrMan->SetDefaultDrawState();
    GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY15);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    DebugFont->setShadowOffset(t2Vector(2.0f, 2.0f));
    DebugFont->setColor(tARGB(1.0f, 0.8f, 0.8f, 0.0f));
    if (!cRenderToggles::m_DisableHUD) {
        DebugFont->setShadowOffset(t2Vector(0.0f, 0.0f));
        UI->render2D();
        WScriptMan->render();
    }
    ScriptEngine->Render();
    LoadIndicator->Render();
    PC_HOOK(game_render_top, this); // PC: the online pre-race's fades and its waiting text (pc/net/prerace.cpp)
    PC_HOOK(track_clear_colour, this); // PC: an imported track's sky clear colour (pc/tracks/sky.cpp)
    GrMan->DrawFrame();
    gSSXAudio->Update(mUpdateTick * kUpdateTime, true); // the ticks since the last picture
    gWorldTriggerManager->Update();
    mUpdateTick = 0;
    return true;
}
#endif

//100%
INCLUDE_ASM("main/gamerender", cGame_renderModels);
#ifdef SKIP_ASM
/** Draws the models in view; only those on its edge are clipped. */
void cGame::renderModels(const FrustumIntersector& fi)
{
    GrMan->SetTexture(GrMan->getEffectTexMap(GrMan->getSpecularTextureId(eRSCamera0)), 1);
    cPS2GraphicsMan* ps2gm = GrMan;
    ps2gm->SetBlendMode(GM_SRCxDST_ALPHA__DSTxONE, 1);
    ps2gm->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
    int renderFlags = 0xC00;
    if (ViewMan->getNumView() >= cGameViewMan::kTwoViews)
        renderFlags = 0x400;
    int num;
    tInstanceRecord* const* instances = fi.getinstancesinside(num);
    for (int i = 0; i < num; i++)
        GrMan->RenderModel(instances[i], 0, 0, renderFlags);
    instances = fi.getinstancescrossing(num);
    for (int i = 0; i < num; i++)
        GrMan->RenderModel(instances[i], 0, 0, renderFlags | 0x20);
}
#endif

//100%
INCLUDE_ASM("main/gamerender", __16cPatchLodContext);
#ifdef SKIP_ASM
// How finely the ground is drawn, seen from one camera (names ours: On Tour draws it another way). A patch's edge gets
// a level from 1 to 3, by its two corners' distance from the eye; the terrain renderer cuts the edge accordingly.
struct cPatchLodContext {
    cBezierMan* bezierMan;          // 0x00
    t4Vector eye;                   // 0x10
    float scale, offset;            // 0x20  level = offset + scale * (the corners' squared distances, added)
    float farLevel, nearLevel;      // 0x28

    cPatchLodContext();
    void submitPatch(tPatchRecord* patch, int clip);
    float getEdgeLevel(float distSqSum) const { return offset + scale * distSqSum; }
};

// The destructor, under retail's name (g++ would give it another): draws the patches. Flags as g++'s: 2 for a local.
extern "C" void patchLodContext_end(cPatchLodContext* self, int flags);

cPatchLodContext::cPatchLodContext()
{
    bezierMan = cBezierMan_TheBezierMan;
    const t4Matrix* view = GrMan->GetView();
    eye = t4Vector(view->getOffset()) * -1.0f;
    view = GrMan->GetView();
    // The view matrix is a rotation and a move: the eye is the move taken back through the rotation.
    eye = t4Vector(eye.x * view->row[0].x + eye.y * view->row[0].y + eye.z * view->row[0].z + eye.w * view->row[0].w,
                   eye.x * view->row[1].x + eye.y * view->row[1].y + eye.z * view->row[1].z + eye.w * view->row[1].w,
                   eye.x * view->row[2].x + eye.y * view->row[2].y + eye.z * view->row[2].z + eye.w * view->row[2].w,
                   eye.x * view->row[3].x + eye.y * view->row[3].y + eye.z * view->row[3].z + eye.w * view->row[3].w);
    farLevel = 1.0f;
    nearLevel = 3.0f;
    eye.w = 1.0f;
    float nearLod = bezierMan->GetNearLOD();
    float farLod = bezierMan->GetFarLOD();
    nearLod = nearLod * nearLod * 2.0f;
    farLod = farLod * farLod * 2.0f;
    scale = (farLevel - nearLevel) / (farLod - nearLod);
    offset = nearLevel - scale * nearLod;
    bezierMan->ClearPatches();
}
#endif

//100%
INCLUDE_ASM("main/gamerender", patchLodContext_end);
#ifdef SKIP_ASM
void patchLodContext_end(cPatchLodContext* self, int flags)
{
    self->bezierMan->DrawPatches();
    if (flags & 1)
        operator_delete((int*)self);
}
#endif

//100%
INCLUDE_ASM("main/gamerender", submitPatch__16cPatchLodContextP12tPatchRecordi);
#ifdef SKIP_ASM
// The parts an edge is cut into, by its level (level 0 does not occur).
extern const unsigned char patchLodContext_fogLevelTable[4];

static inline float bracketLevel(float level, float lo, float hi)
{
    return level >= lo ? MinOf(level, hi) : lo;
}

void cPatchLodContext::submitPatch(tPatchRecord* patch, int clip)
{
    float farLevel = this->farLevel;
    float dx, dy, dz;
    dx = eye.x - patch->m_corners[0].x;
    dy = eye.y - patch->m_corners[0].y;
    dz = eye.z - patch->m_corners[0].z;
    float distSq0 = dx * dx + dy * dy + dz * dz;
    dx = eye.x - patch->m_corners[1].x;
    dy = eye.y - patch->m_corners[1].y;
    dz = eye.z - patch->m_corners[1].z;
    float distSq1 = dx * dx + dy * dy + dz * dz;
    dx = eye.x - patch->m_corners[2].x;
    dy = eye.y - patch->m_corners[2].y;
    dz = eye.z - patch->m_corners[2].z;
    float distSq2 = dx * dx + dy * dy + dz * dz;
    dx = eye.x - patch->m_corners[3].x;
    dy = eye.y - patch->m_corners[3].y;
    dz = eye.z - patch->m_corners[3].z;
    float distSq3 = dx * dx + dy * dy + dz * dz;
    float level01 = getEdgeLevel(distSq0 + distSq1);
    float level23 = getEdgeLevel(distSq2 + distSq3);
    float level02 = getEdgeLevel(distSq0 + distSq2);
    float level13 = getEdgeLevel(distSq1 + distSq3);
    float nearLevel = this->nearLevel;
    level01 = bracketLevel(level01, farLevel, nearLevel);
    level23 = bracketLevel(level23, farLevel, nearLevel);
    level02 = bracketLevel(level02, farLevel, nearLevel);
    level13 = bracketLevel(level13, farLevel, nearLevel);
    unsigned char edgeLods[4];
    int textureIds[2];
    unsigned char lod01 = patchLodContext_fogLevelTable[(int)level01];
    unsigned char lod23 = patchLodContext_fogLevelTable[(int)level23];
    unsigned char lod02 = patchLodContext_fogLevelTable[(int)level02];
    unsigned char lod13 = patchLodContext_fogLevelTable[(int)level13];
    edgeLods[0] = lod01;
    edgeLods[1] = lod23;
    edgeLods[2] = lod02;
    edgeLods[3] = lod13;
    textureIds[0] = patch->m_sTextures[0];
    textureIds[1] = patch->m_sTextures[1];
    bezierMan->AddPatch(patch, edgeLods, textureIds, clip);
}
#endif

//100%
INCLUDE_ASM("main/gamerender", renderPatches__5cGameRC18FrustumIntersector);
#ifdef SKIP_ASM
/** Draws the ground. The cache of its finished patches is brought up to date once a picture, with the first view. */
void cGame::renderPatches(const FrustumIntersector& fi)
{
    cPatchLodContext lods;
    int num;
    tPatchRecord* const* patches = fi.getpatchesinside(num);
    for (int i = 0; i < num; i++)
        lods.submitPatch(patches[i], false);
    patches = fi.getpatchescrossing(num);
    for (int i = 0; i < num; i++)
        lods.submitPatch(patches[i], true);
    if (ViewMan->getCurrentViewNum() == 0)
        cBezierMan_TheBezierMan->UpdatePatchesCache();
    patchLodContext_end(&lods, 2);
}
#endif

//100%
INCLUDE_ASM("main/gamerender", renderFogVolumes__5cGameRC18FrustumIntersector);
#ifdef SKIP_ASM
void cGame::renderFogVolumes(const FrustumIntersector& fi)
{
    int num;
    tParticleInstanceRecord* const* volumes = fi.getfogvolumesinside(num);
    if (num != 0)
        FogMan->addFogInstance(volumes, num, GM_CLIPCODE_INSIDE);
    volumes = fi.getfogvolumescrossing(num);
    if (num != 0)
        FogMan->addFogInstance(volumes, num, GM_CLIPCODE_CROSSING);
    FogMan->render();
}
#endif

//100%
INCLUDE_ASM("main/gamerender", renderLightHalos__5cGameRC18FrustumIntersectori);
#ifdef SKIP_ASM
void cGame::renderLightHalos(const FrustumIntersector& fi, int ViewID)
{
    LensFxMan->mbLocked = true;
    LensFxMan->Reset(ViewID);
    int num;
    tHaloRecord* const* halos = fi.gethalorecordsinside(num);
    if (num != 0)
        LensFxMan->AddLightHalos(halos, num, GM_CLIPCODE_INSIDE, ViewID);
    halos = fi.gethalorecordscrossing(num);
    if (num != 0)
        LensFxMan->AddLightHalos(halos, num, GM_CLIPCODE_CROSSING, ViewID);
    LensFxMan->render(ViewID);
    LensFxMan->mbLocked = false;
}
#endif

//100%
INCLUDE_ASM("main/gamerender", renderVideo__5cGame);
#ifdef SKIP_ASM
/** A cut scene's picture: the script engine draws the film, the world only its effects (bucket 3: the transitions). */
void cGame::renderVideo()
{
    for (unsigned int i = 0; i < ViewMan->getNumView(); i++) {
        ViewMan->setCurrentViewNum(i);
        cCamera* cam = ViewMan->getCurrentView();
        GrMan->SetViewportWindow1(ViewMan->getViewRect(i), 1);
        GrMan->SetViewportPerspective(cam->View, cam->Near, cam->Far);
        GrMan->SetView1(cam->CamMat);
        GrMan->SetTexture(GrMan->getEffectTexMap(GrMan->getSpecularTextureId(eRSCamera0)), 1);
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 1);
        GrMan->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
        GrMan->SetPixelTest(GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 13);
        GrMan->SetDrawLayer(GM_DRAWLAYER_GAME);
        gBucketMan.renderBucket(kBucket_Effects);
    }
    GrMan->SetViewportWindow(0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
    GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY15);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    DebugFont->setScale(0.8f, 0.8f);
    DebugFont->setShadowOffset(t2Vector(2.0f, 2.0f));
    DebugFont->setColor(tARGB(1.0f, 0.8f, 0.8f, 0.0f));
    ScriptEngine->Render();
    UI->render2D();
    LoadIndicator->Render();
    if (MenuSys->isActive()) {
        MenuSys->render();
        DebugFont->setShadowOffset(t2Vector(2.0f, 2.0f));
        DebugFont->setColor(tARGB(1.0f, 0.8f, 0.8f, 0.0f));
    }
    GrMan->SetScreenClearColour(tRGB(0.0f, 0.0f, 0.0f));
    PC_HOOK(track_clear_colour, this); // PC: an imported track's sky clear colour (pc/tracks/sky.cpp)
    int depthFog = cDepthFog::Enable(); // a film has no fog
    cDepthFog::Enable() = 0;
    GrMan->DrawFrame();
    cDepthFog::Enable() = depthFog;
    gSSXAudio->Update(mUpdateTick * kUpdateTime, true);
    gWorldTriggerManager->Update();
    mUpdateTick = 0;
}
#endif
