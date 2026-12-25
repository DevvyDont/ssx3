#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "main/loadindicator.h"
#include "ui/uistate.h"
#include "object/bucketman.h"
#include "ai/player.h"
#include "replay/replay.h"
#include "visualfx/fog.h"
#include "visualfx/lensfx.h"
#include "wscript/wscriptman.h"
#include "object/flagset.h"
#include "visualfx/snowfall.h"
#include "ui/uiengine.h"
#include "object/skybox.h"
#include "ui/uiinput.h"
#include "bx/appman.h"
#include "main/gamestate.h"
#include "main/fadescreen.h"
#include "pc_hook.h"
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "main/loadscreens.h"
#include "sound/ssxaudio.h"
#include "render/ps2graphicsman.h"
#include "render/playerlights.h"
#include "render/2drender.h"
#include "be/beintnetwork.h"
#include "bx/bigfile.h"
#include "scripter/ssxscriptengine.h"
#include "main/streampause.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/bezierman.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "input/padcache.h"
#include "main/gamemode.h"
#include "render/garbageman.h"
#include "util/locale.h"
#include "visualfx/cutscenetransitionman.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "fe/feinput.h"
#include "fe/hudradar.h"
#include "fe/ovstatehud.h"
#include "main/gameobjnodes.h"
#include "object/railmannode.h"
#include "render/graphicsman.h"
#include "sound/audiointerface.h"
#include "ui/uivector.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/visualeffectsman.h"
#include "fe/fesound.h"
#include "visualfx/splashfx.h"
#include "visualfx/transitionman.h"
#include "fe/fecustom.h"
#include "fe/fereal.h"
#include "fe/festateprogressive.h"
#include "libc.h"
#include "fe/festatememcard.h"
#include "bx/math3d.h"
#include "ealib/shape.h"
#include "placementnew.h"
#include "be/beintaggression.h"
#include "camera/race/racecontroller.h"

//100%
INCLUDE_ASM("main/loadscreens", drawSplash__11cLoadScreeni);
#ifdef SKIP_ASM
#include "bx/math3d.h"
#include "replay/bxreplayframe.h"

struct sQuadVtx {
    sQuadVtx() {}
    float u, v, q, pad;
    int r, g, b, a;
    t4Vector pos;
};

/**
 * Draws the current texture over a unit quad: sets the draw state's texture (+0x10) to @p value and draws four
 * vertices.
 *
 * The vertices span (0, 0)-(1, 1) with matching texture coordinates, colour 0x80 (neutral) in all channels and q = 1;
 * they go to GrMan's RenderTriStrip (vtable slot 71) with count 4.
 *
 * @param value  the texture id
 */
void cLoadScreen::drawSplash(int value)
{
    sQuadVtx verts[4];
    t4Vector cornerPos;
    int i;

    for (i = 0; i < 4; i++) {
        verts[i].a = 0x80;
        verts[i].r = 0x80;
        verts[i].g = 0x80;
        verts[i].b = 0x80;
        verts[i].q = 1.0f;
    }
    cornerPos.x = 0.0f; cornerPos.y = 0.0f; cornerPos.z = 0.0f; cornerPos.w = 1.0f;
    verts[0].pos = cornerPos;
    cornerPos.x = 1.0f; cornerPos.y = 0.0f; cornerPos.z = 0.0f;
    verts[1].pos = cornerPos;
    cornerPos.x = 0.0f; cornerPos.y = 1.0f; cornerPos.z = 0.0f;
    verts[2].pos = cornerPos;
    cornerPos.x = 1.0f; cornerPos.y = 1.0f; cornerPos.z = 0.0f;
    verts[3].pos = cornerPos;
    verts[0].u = 0.0f; verts[0].v = 0.0f;
    verts[1].u = 1.0f; verts[1].v = 0.0f;
    verts[2].u = 0.0f; verts[2].v = 1.0f;
    verts[3].u = 1.0f; verts[3].v = 1.0f;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = value;
    GrMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loseFocus__11cLoadScreen);
#ifdef SKIP_ASM
/**
 * Lets a load screen lose focus only when the app's progress value (cAppMan_TheAppMan + 0x38) is exactly 100.
 *
 * Then it returns its fade's loseFocus (cFadeScreen::loseFocus); otherwise false. It fills the loseFocus slot (+0x24)
 * of cFELoadScreen_vtbl and cLoadScreen_vtbl.
 *
 * @return cFadeScreen::loseFocus's result, or false
 */
bool cLoadScreen::loseFocus()
{
    if (cAppMan_TheAppMan->LoadTimer.loadpercent == 100.0f) {
        if (PC_HOOK_HANDLED(fe_load_hold, this))    // PC: the online results' shortest showing (pc/hub/hubreturn.cpp)
            return false;
        return cFadeScreen::loseFocus();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__11cLoadScreen);
#ifdef SKIP_ASM
/**
 * Updates a load screen: runs its fade's update (cFadeScreen::update).
 *
 * It fills the update slot (+0x34) of the load-screen vtable cLoadScreen_vtbl; cFELoadScreen::update and the pre-start
 * screens' updates call it too.
 */
void cLoadScreen::update()
{
    cFadeScreen::update();
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", __11cFadeScreen);
#ifdef SKIP_ASM
/**
 * Constructs a screen fade: vtable cFadeScreen_vtbl, fade timer (+0x4) 0.2, ending flag (+0x8) 0.
 *
 * cGame::cGame, cFE::cFE, the debug front end and the load-screen constructors call it for their fade base.
 */
cFadeScreen::cFadeScreen()
{
    FadeTimer = 0.2f;
    IsEnding = 0;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loseFocus__11cFadeScreen);
#ifdef SKIP_ASM
/**
 * Starts the screen fade-out and reports whether it has gone far enough.
 *
 * Sets the fade-out flag (offset 8), which makes the per-frame update raise the fade level by 1/60; the level
 * starts at 0.2 when constructed.
 *
 * @return true once the fade level (offset 4) is at least 0.2
 */
bool cFadeScreen::loseFocus()
{
    IsEnding = 1;
    return FadeTimer >= 0.2f;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__11cFadeScreen);
#ifdef SKIP_ASM
/**
 * Advances a screen fade by one frame.
 *
 * While IsEnding (+0x8) is set adds 1/60 to FadeTimer (+0x4); otherwise subtracts 1/60 and clamps at 0. The growing
 * side is not clamped here (also so in On Tour).
 */
void cFadeScreen::update()
{
    if (IsEnding != 0) {
        FadeTimer += 1.0f / 60.0f;
    } else {
        FadeTimer -= 1.0f / 60.0f;
        if (FadeTimer < 0.0f) {
            FadeTimer = 0.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", drawFade__11cFadeScreen);
#ifdef SKIP_ASM
static inline float Clamp231D60(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Draws a screen fade: a full-screen quad whose alpha is the fade timer times 5, clamped to [0, 1].
 *
 * Does nothing and returns false while the timer (+0x4) is 0 or less. Otherwise pushes a copy of the draw state, resets
 * it to sDrawState::s_defaultDrawState, sets the full-screen viewport and the identity matrix and the blend bits, draws
 * a quad from (-1, -1) to (1, 1) with colour {alpha, 0, 0, 0} through c2DRender_drawRect4 (G2D), and pops the draw
 * state. cGame::render, cRealFE::render, cDebugFE::render and cFELoadScreen::render call it.
 *
 * @return true once the fade is fully opaque (alpha >= 1)
 */
bool cFadeScreen::drawFade()
{
    if (FadeTimer > 0.0f) {
    cPS2GraphicsMan* ctx = GrMan;
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    ctx->m_pCurrentDrawState++;
    *GrMan->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    GrMan->SetViewportOrthographic(-1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity);
    GrMan->m_pCurrentDrawState->m_bitGroups[2] |= 0x3E0;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = (GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0x1800000) | 0x1000000;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] &= ~0x300000;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] &= ~0xFF000;
    float alpha = Clamp231D60(FadeTimer * 5.0f, 0.0f, 1.0f);
    float minCorner[2];
    float maxCorner[2];
    float col[4];
    minCorner[0] = -1.0f;
    minCorner[1] = -1.0f;
    maxCorner[0] = 1.0f;
    maxCorner[1] = 1.0f;
    col[0] = alpha;
    col[1] = 0.0f;
    col[2] = 0.0f;
    col[3] = 0.0f;
    G2D->drawRect4(minCorner, maxCorner, col, 0.0f);
    GrMan->m_pCurrentDrawState--;
    return alpha >= 1.0f;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__14cLoadIndicator);
#ifdef SKIP_ASM
/**
 * Advances the load indicator's animation phase by one frame (1/60), wrapping it to [0, 1).
 */
void cLoadIndicator::update()
{
    phase += 1.0f / 60.0f;
    phase -= FloorF(phase);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__14cLoadIndicator);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

struct sGs_1FC0 {
    unsigned int w0;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    unsigned int f8_0 : 5;
    unsigned int f8_5 : 5;
    unsigned int f8_10 : 19;
    unsigned int f8_29 : 3;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
    void SetF10(int v) { f10 = v; }
};

extern sGs_1FC0 sDrawState_s_defaultDrawState_1FC0 __asm__("sDrawState_s_defaultDrawState");

// GrMan's current draw state by bit field.
static inline sGs_1FC0* drawStateBits(cPS2GraphicsMan* graphicsMan)
{
    return (sGs_1FC0*)graphicsMan->m_pCurrentDrawState;
}

/**
 * Draws the load indicator: a pulsing sprite at (599, 445) in a full-screen 2D pass.
 *
 * Pushes a copy of the draw state, begins a scene and 2D mode, resets the state to sDrawState::s_defaultDrawState with
 * its blend bits, loads t4mat_Identity, sets the full-screen viewport (640x480) and the texture LoadIconTextureID
 * (SSXApp + 0xA0). The sprite is 18 high and (sin(2 * pi * phase) + 1) * 9 wide, phase being the first field (advanced
 * by cLoadIndicator::update); its colour (+0xC) takes the field at +0x4 as its first component. Then ends 2D mode and
 * the scene and pops the draw state. The pre-start load screens call it.
 */
void cLoadIndicator::render()
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->m_pCurrentDrawState[1] = ps2GraphicsMan->m_pCurrentDrawState[0];
    ps2GraphicsMan->m_pCurrentDrawState++;
    GrMan->PushViewport();
    GrMan->PushView();
    *drawStateBits(GrMan) = sDrawState_s_defaultDrawState_1FC0;
    drawStateBits(GrMan)->f4_23 = 2;
    drawStateBits(GrMan)->f4_20 = 0;
    drawStateBits(GrMan)->f4_12 = 20;
    drawStateBits(GrMan)->f4_2 = 5;
    drawStateBits(GrMan)->f8_5 = 0x1F;
    GrMan->SetView1(t4mat_Identity);
    {
        GrMan->SetViewportWindow(0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
    }
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    float pulse = fCos(phase * 6.2831855f);
    t2Vector size((pulse + 1.0f) * 9.0f, 18.0f);
    t4Vector pos;
    pos.x = 599.0f;
    pos.y = 445.0f;
    pos.z = 0.0f;
    pos.w = 1.0f;
    int f10v = SSXApp->LoadIconTextureID;
    // stored through a plain pointer: an in-struct store would let GrMan's later reload be dropped
    short* textureId = &GrMan->m_pCurrentDrawState->m_textureState.m_texid[0];
    *textureId = f10v;
    colour.A = alpha;
    t2Vector uv0(0.0f, 0.0f);
    t2Vector uv1(1.0f, 1.0f);
    GrMan->DrawSprite(pos, size, uv0, uv1, colour);
    GrMan->PopView();
    GrMan->PopViewport();
    GrMan->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", __15cPreStartScreen);
#ifdef SKIP_ASM
/**
 * Constructs the pre-start screen app module: installs its vtable (cPreStartScreen_vtbl) and clears its timer
 * (progressivetimer) and the init load screen it creates (nextscreen).
 */
cPreStartScreen::cPreStartScreen()
{
    progressivetimer = 0.0f;
    nextscreen = 0;
}
#endif

// A tRGB built from its three components (the clear colour the render slots pass to SetScreenClearColour).
struct tRGBInit : tRGB {
    tRGBInit(float r, float g, float b) { R = r; G = g; B = b; }
};

//100%
INCLUDE_ASM("main/loadscreens", update__15cPreStartScreen);
#ifdef SKIP_ASM
/**
 * Updates the pre-start screen: animates and fades in the load indicator and queues the init load screen.
 *
 * Steps the indicator's phase (cLoadIndicator::update) and raises its fade level (alpha) by 1/12 per frame up to 1.
 * When no next module is queued it creates a cInitLoadScreen ("InitLoadScreen"), keeps it in nextscreen and queues
 * it.
 *
 * The screen's timer (progressivetimer) gains 1/60 per frame, plus 0.15 while a pad is connected (PadCache's
 * NumPadDevices). When pad 0's sample has 11 or more values with values 8 and 10 nonzero, it sets the init load
 * screen's progressive flag, which probably makes the start screen it creates open in mode 2.
 */
void cPreStartScreen::update()
{
    SSXApp->LoadIndicator->update();
    float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
    *fade += 1.0f / 12.0f;
    if (*fade > 1.0f) {
        *fade = 1.0f;
    }
    if (SSXApp->LoadingModule == 0) {
        cInitLoadScreen* loadScreen = new ("InitLoadScreen", 0x100, 0) cInitLoadScreen;
        cAppMan* app = SSXApp;
        nextscreen = loadScreen;
        app->setNextModule(loadScreen);
    }
    progressivetimer += 1.0f / 60.0f;
    if (PadCache->NumPadDevices > 0) {
        progressivetimer += 0.15f;
        if (PadCache->numButtons(0) >= 11) {
            if (((float*)PadCache->buttonValues(0))[8] != 0.0f && ((float*)PadCache->buttonValues(0))[10] != 0.0f) {
                nextscreen->progressive = 1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__15cPreStartScreen);
#ifdef SKIP_ASM
/**
 * Renders the pre-start screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Returns false without drawing while GrMan's IsRenderReady (slot 17) is 0. Otherwise sets the clear colour to (0, 0,
 * 0) (SetScreenClearColour, slot 15), draws SSXApp's load indicator (cLoadIndicator::render) and the frame (DrawFrame,
 * slot 20). Render slot (+0x3C) of cPreStartScreen_vtbl.
 *
 * @return true when a frame was drawn
 */
bool cPreStartScreen::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    SSXApp->LoadIndicator->render();
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loseFocus__15cPreStartScreen);
#ifdef SKIP_ASM
/**
 * Lets the pre-start screen lose focus once its timer (+0x4) reaches 0.75.
 *
 * LoseFocus slot (+0x24) of cPreStartScreen_vtbl.
 *
 * @return true when the timer is at least 0.75
 */
bool cPreStartScreen::loseFocus()
{
    if (progressivetimer < 0.75f) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", _$_15cInitLoadScreen);
#ifdef SKIP_ASM
/**
 * Destroys the start-up load screen: it owns nothing of its own, so the inlined cAppModule destructor only puts back
 * the root module vtable cAppModule_vtbl, and g++ frees the object when asked.
 */
cInitLoadScreen::~cInitLoadScreen()
{
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", load__15cInitLoadScreen);
#ifdef SKIP_ASM
/**
 * Runs the application's initial load for the init load screen (SSXApp->initload()).
 */
void cInitLoadScreen::load()
{
    SSXApp->initload();
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__15cInitLoadScreen);
#ifdef SKIP_ASM
/**
 * Updates the initial load screen: animates and fades the load indicator, then queues the start screen.
 *
 * Steps the indicator's phase (cLoadIndicator::update); its alpha (SSXApp's load indicator + 0x4) falls by 1/12 per
 * frame while the ending flag (+0x8) is set and rises otherwise, clamped to [0, 1]. When no next module is queued
 * (SSXApp + 0x4), creates a start screen (0x1C bytes, tag "StartScreen") of type eStartScreen_Progressive when the
 * progressive flag (+0x4) is set, otherwise eStartScreen_Legal, and queues it with cAppMan::setNextModule. Update slot
 * (+0x34) of cInitLoadScreen_vtbl.
 */
void cInitLoadScreen::update()
{
    SSXApp->LoadIndicator->update();
    if (ending != 0) {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade -= 1.0f / 12.0f;
        if (*fade < 0.0f) {
            *fade = 0.0f;
        }
    } else {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade += 1.0f / 12.0f;
        if (*fade > 1.0f) {
            *fade = 1.0f;
        }
    }
    if (SSXApp->LoadingModule == 0) {
        SSXApp->setNextModule(new ("StartScreen", 0x100, 0)
            cStartScreen(progressive ? cStartScreen::eStartScreen_Progressive : cStartScreen::eStartScreen_Legal));
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__15cInitLoadScreen);
#ifdef SKIP_ASM
/**
 * Renders the initial load screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Same body as cPreStartScreen::render: IsRenderReady (slot 17), SetScreenClearColour (slot 15) with (0, 0, 0), the
 * load indicator (cLoadIndicator::render) and DrawFrame (slot 20). Render slot (+0x3C) of cInitLoadScreen_vtbl.
 *
 * @return true when a frame was drawn
 */
bool cInitLoadScreen::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    SSXApp->LoadIndicator->render();
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loseFocus__15cInitLoadScreen);
#ifdef SKIP_ASM
/**
 * Asks the initial load screen to finish: sets the ending flag (+0x8) and lets it lose focus once the load indicator
 * has faded out.
 *
 * LoseFocus slot (+0x24) of cInitLoadScreen_vtbl.
 *
 * @return true when the load indicator's alpha (+0x4) is 0
 */
bool cInitLoadScreen::loseFocus()
{
    ending = 1;
    return SSXApp->LoadIndicator->alpha == 0.0f;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", load__18cPreGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Loads nothing: the pre-game load screen has no data of its own (empty, as in On Tour).
 */
void cPreGameLoadScreen::load()
{
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", load__16cPreFELoadScreen);
#ifdef SKIP_ASM
/**
 * Does nothing: the load slot (+0x14) of cPreFELoadScreen_vtbl, the pre-front-end load screen's vtable.
 */
void cPreFELoadScreen::load()
{
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", __18cPreGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Constructs a pre-game load screen: stores its vtable (cPreGameLoadScreen_vtbl) and clears the ending flag (+0x4).
 */
cPreGameLoadScreen::cPreGameLoadScreen()
{
    ending = 0;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", __16cPreFELoadScreen);
#ifdef SKIP_ASM
/**
 * Constructs the pre-front-end load screen: clears the ending flag (+0x4) and stores the vtable cPreFELoadScreen_vtbl.
 *
 * cFECustom_getNextState, cGame_exit and cDebugMenuScreen::update build it when they go back to the front end.
 */
cPreFELoadScreen::cPreFELoadScreen()
{
    ending = 0;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", _$_18cPreGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Destroys the pre-game load screen: it owns nothing of its own, so the inlined cAppModule destructor only puts back
 * the root module vtable cAppModule_vtbl, and g++ frees the object when asked.
 */
cPreGameLoadScreen::~cPreGameLoadScreen()
{
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", _$_16cPreFELoadScreen);
#ifdef SKIP_ASM
/**
 * Destroys the pre-front-end load screen: it owns nothing of its own, so the inlined cAppModule destructor only puts
 * back the root module vtable cAppModule_vtbl, and g++ frees the object when asked.
 *
 * Destructor slot (+0xC) of cPreFELoadScreen_vtbl.
 */
cPreFELoadScreen::~cPreFELoadScreen()
{
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loseFocus__18cPreGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Asks the pre-game load screen to finish: sets the ending flag (+0x4) and lets it lose focus once the load indicator
 * has faded out.
 *
 * LoseFocus slot (+0x24) of cPreGameLoadScreen_vtbl.
 *
 * @return true when the load indicator's alpha (+0x4) is 0
 */
bool cPreGameLoadScreen::loseFocus()
{
    ending = 1;
    return SSXApp->LoadIndicator->alpha == 0.0f;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loseFocus__16cPreFELoadScreen);
#ifdef SKIP_ASM
/**
 * Asks the pre-front-end load screen to finish: sets the ending flag (+0x4) and lets it lose focus once the load
 * indicator has faded out.
 *
 * LoseFocus slot (+0x24) of cPreFELoadScreen_vtbl.
 *
 * @return true when the load indicator's alpha (+0x4) is 0
 */
bool cPreFELoadScreen::loseFocus()
{
    ending = 1;
    return SSXApp->LoadIndicator->alpha == 0.0f;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__18cPreGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Renders the pre-game load screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Same body as cPreStartScreen::render (IsRenderReady, SetScreenClearColour (0, 0, 0), cLoadIndicator::render, DrawFrame). Render slot
 * (+0x3C) of cPreGameLoadScreen_vtbl.
 *
 * @return true when a frame was drawn
 */
bool cPreGameLoadScreen::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    SSXApp->LoadIndicator->render();
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__16cPreFELoadScreen);
#ifdef SKIP_ASM
/**
 * Renders the pre-front-end load screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Same body as cPreStartScreen::render (IsRenderReady, SetScreenClearColour (0, 0, 0), cLoadIndicator::render, DrawFrame). Render slot
 * (+0x3C) of cPreFELoadScreen_vtbl.
 *
 * @return true when a frame was drawn
 */
bool cPreFELoadScreen::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    if (!PC_HOOK_HANDLED(fe_preload_2d, this))  // PC: after an online race, pc/ui's results instead (pc/hub)
        SSXApp->LoadIndicator->render();
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__18cPreGameLoadScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cAppMan;
void cAppMan_setNextModule(cAppMan* self, unsigned int module) __asm__("setNextModule__7cAppManP10cAppModule");

/**
 * Updates the pre-game load screen: animates and fades the load indicator, then queues the game load screen.
 *
 * Steps the indicator's phase (cLoadIndicator::update); its alpha falls by 1/12 per frame while the ending flag is set
 * and rises otherwise, clamped to [0, 1]. When no next module is queued (SSXApp's LoadingModule), allocates 0x18 bytes
 * tagged "cGameLoadScreen", builds the fade base (cFadeScreen::cFadeScreen), stores cGameLoadScreen_vtbl, clears mpUI
 * and both mTexID and queues it with cAppMan::setNextModule. Update slot (+0x34) of cPreGameLoadScreen_vtbl.
 */
// Matches only with exceptions enabled for this unit (UNIT_CFLAGS "-fexceptions" in configure.py).
// `endingThenModule` is reused for the fade direction and the module handle: one variable spanning both blocks is
// what gives the retail register allocation (the handle is taken before the fields are filled in).
void cPreGameLoadScreen::update()
{
    int endingThenModule;
    SSXApp->LoadIndicator->update();
    endingThenModule = ending != 0;
    if (endingThenModule) {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade -= 1.0f / 12.0f;
        if (*fade < 0.0f) {
            *fade = 0.0f;
        }
    } else {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade += 1.0f / 12.0f;
        if (*fade > 1.0f) {
            *fade = 1.0f;
        }
    }
    if (SSXApp->LoadingModule == 0) {
        // ORIGINAL-PTR: the retail symbol cAppMan::setNextModule mangles the module parameter as unsigned
        // int, so the original held the new module as that integer too
        endingThenModule = (unsigned int)new ("cGameLoadScreen", 0x100, 0) cGameLoadScreen;
        cAppMan_setNextModule((cAppMan*)SSXApp, endingThenModule);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__16cPreFELoadScreen);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Updates the pre-front-end load screen: animates and fades the load indicator and queues the front-end load.
 *
 * Steps the indicator's phase (cLoadIndicator::update); its fade level (alpha) falls by 1/12 per frame while the
 * ending flag is set and rises otherwise. When no next module is queued it creates a cFELoadScreen ("FELoad",
 * 0x1C bytes; mpUI and both mTexID cleared) and queues it.
 */
// Same shape as cPreGameLoadScreen::update (see the note there): exceptions enabled for this unit, `endingThenModule`
// reused.
void cPreFELoadScreen::update()
{
    int endingThenModule;
    SSXApp->LoadIndicator->update();
    endingThenModule = ending != 0;
    if (endingThenModule) {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade -= 1.0f / 12.0f;
        if (*fade < 0.0f) {
            *fade = 0.0f;
        }
    } else {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade += 1.0f / 12.0f;
        if (*fade > 1.0f) {
            *fade = 1.0f;
        }
    }
    if (SSXApp->LoadingModule == 0) {
        // ORIGINAL-PTR: the retail symbol cAppMan::setNextModule mangles the module parameter as unsigned
        // int, so the original held the new module as that integer too
        endingThenModule = (unsigned int)new ("FELoad", 0x100, 0) cFELoadScreen;
        cAppMan_setNextModule((cAppMan*)SSXApp, endingThenModule);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", __12cStartScreeni);
#ifdef SKIP_ASM
/**
 * Constructs a start screen of a type: its inline cLoadScreen base builds the fade base (cFadeScreen::cFadeScreen) and
 * clears the UI engine pointer (+0xC); then it stores the vtable cStartScreen_vtbl and the type (+0x18).
 *
 * cInitLoadScreen's update (cInitLoadScreen::update) builds it with type 2 (progressive) or 0.
 *
 * @param screenType  the start screen type (eStartScreenType: 0 shows the memory card state, 2 the progressive-scan
 *                    state)
 */
cStartScreen::cStartScreen(int screenType)
{
    meStartScreen_type = screenType;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", load__12cStartScreen);
#ifdef SKIP_ASM
// malloc-like allocation (gcc treats operator new results as unaliased)
extern "C" void* cUIState_cUIState(void* self, void* engine);


/**
 * Loads the start screen: creates its UI engine from "data/ui/su" and pushes the memory card or progressive-scan state.
 *
 * Calls GrMan's InitTextures (slot 44) with 0x100, builds a 0x70-byte UI engine (tag "UIEngine") into mpUI, loads
 * "data/ui/su" (cUIEngine::loadFile), gives it SSXApp's FELocale (mpLocaleInterface) and Fonts (mpFontInterface) and a
 * new 0x1C-byte cFEInput (tag "GLUIInput", vtable cFEInput_vtbl, fields cleared) as its mpInput. Type
 * (meStartScreen_type) eStartScreen_Legal pushes a cFEStateMemCard (584 bytes, cFEStateMemCard::cFEStateMemCard);
 * eStartScreen_Progressive pushes a 72-byte "cFEStateProgressive" (cUIState base cUIState_cUIState, vtable
 * cFEStateProgressive_vtbl); any other type pushes nothing. Load slot (+0x14) of cStartScreen_vtbl.
 */
void cStartScreen::load()
{
    GrMan->InitTextures(0x100);
    cUIEngine* ui = new ("UIEngine", 0x100, 0) cUIEngine;
    mpUI = ui;
    ui->loadFile("data/ui/su");
    mpUI->mpLocaleInterface = SSXApp->FELocale;
#if RETAIL_VTABLES
    cFEInput* input = (cFEInput*)operator new(0x1C, "GLUIInput", 0x100, 0);
    input->mPadNum = 0;
    VPTR_OF(cUIInput, input) = cFEInput_vtbl;
    input->mpInput = 0;
    input->mbKeyReady = 0;
    input->miVKey = 0;
    input->miAsciiKey = 0;
#else
    cFEInput* input = new ("GLUIInput", 0x100, 0) cFEInput;
#endif /* RETAIL_VTABLES */
    mpUI->mpInput = input;
    mpUI->mpFontInterface = SSXApp->Fonts;
    int mode = meStartScreen_type;
    if (mode == eStartScreen_Legal) {
        void* item = new ("cFEStateMemCard", 0, 0) cFEStateMemCard(mpUI);
        mpUI->mStateStack.push((cUIState*)item);
    } else if (mode == eStartScreen_Progressive) {
        cUIState* progressiveState = new ("cFEStateProgressive", 0, 0) cFEStateProgressive(mpUI);
        mpUI->mStateStack.push(progressiveState);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", gainFocus__12cStartScreen);
#ifdef SKIP_ASM
// Clearing through a pointer keeps the stores ahead of the reload of GrMan.
static inline void clear_2C98(int* p)
{
    *p = 0;
}

/**
 * Starts the start screen: uploads textures, resets the display tick count (+0x14) and turns off depth fog, screen tint
 * and light glow.
 *
 * Calls cGraphicsMan::UploadTextures, clears cDepthFog::m_Enable, cScreenTint::m_Enable and cLightGlow::m_Enable and
 * sets the clear colour to (0, 0, 0) (SetScreenClearColour, slot 15). GainFocus slot (+0x2C) of cStartScreen_vtbl.
 */
void cStartScreen::gainFocus()
{
    GrMan->UploadTextures();
    DisplayTicks = 0;
    clear_2C98(&cDepthFog::m_Enable);
    clear_2C98(&cScreenTint::m_Enable);
    clear_2C98(&cLightGlow::m_Enable);
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
}
#endif


//100%
INCLUDE_ASM("main/loadscreens", loseFocus__12cStartScreen);
#ifdef SKIP_ASM
/**
 * Lets the start screen lose focus when its fade allows it: returns its fade's loseFocus (cFadeScreen::loseFocus).
 *
 * LoseFocus slot (+0x24) of cStartScreen_vtbl.
 *
 * @return cFadeScreen::loseFocus's result
 */
bool cStartScreen::loseFocus()
{
    return cFadeScreen::loseFocus();
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__12cStartScreen);
#ifdef SKIP_ASM
/**
 * Updates the start screen: runs the load-screen update (cLoadScreen::update), updates the UI engine (cUIEngine::update
 * on +0xC) and counts a display tick (+0x14).
 *
 * Update slot (+0x34) of cStartScreen_vtbl.
 */
void cStartScreen::update()
{
    cLoadScreen::update();
    mpUI->update();
    (DisplayTicks)++;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", purge__12cStartScreen);
#ifdef SKIP_ASM
/**
 * Purges the start screen: flushes the renderer, destroys the UI engine and purges textures.
 *
 * Calls GrMan's FlushRenderer (slot 19), deletes the UI engine mpUI when set, clears the pointer and calls
 * cGraphicsMan::PurgeTextures. Purge slot (+0x1C) of cStartScreen_vtbl.
 */
void cStartScreen::purge()
{
    GrMan->FlushRenderer();
    delete mpUI;
    mpUI = 0;
    GrMan->PurgeTextures();
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__12cStartScreen);
#ifdef SKIP_ASM
/**
 * Renders the start screen once the renderer is ready: the UI engine unless the fade covers the screen, then the frame.
 *
 * Returns false while GrMan's IsRenderReady (slot 17) is 0. Otherwise draws the fade (cFadeScreen::drawFade) and, when
 * it is not fully opaque, the UI engine (cUIEngine::render2D on +0xC), then DrawFrame (slot 20). Render slot (+0x3C) of
 * cStartScreen_vtbl.
 *
 * @return true when a frame was drawn
 */
bool cStartScreen::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    if (!drawFade()) {
        mpUI->render2D();
    }
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", load__15cGameLoadScreen);
#ifdef SKIP_ASM
// malloc-like allocation (gcc treats operator new results as unaliased)
// PORT: cGameLoadScreen::loadTexture takes (self) but this caller passes (self, 0).
extern "C" void cGameLoadScreen_loadTexture_2E20(void* self, int a1) __asm__("loadTexture__15cGameLoadScreen");


// The UI engine's input, a cFEInput built inline (member names cFEInput's, fe/feinput.h; its constructor is not
// called: retail stores the vptr and clears the members itself).
struct sNode_2E20 {
    int mKey;                       // 0x00
    char mPadNum;                   // 0x04
    void* vtbl;                     // 0x08
    int mbKeyReady;                 // 0x0C
    int miVKey;                     // 0x10
    int miAsciiKey;                 // 0x14
    int mpInput;                    // 0x18
};

struct cLoadItemA_2E20 {
    char pad[0x48];
    cLoadItemA_2E20(void* ui)
    {
        cUIState_cUIState(this, ui);
        *(void**)(pad + 8) = cGameLoadStateOutLodge_vtbl;
        gInLodge = 0;
    }
};

struct cLoadItemB_2E20 {
    char pad[0x48];
    cLoadItemB_2E20(void* ui)
    {
        cUIState_cUIState(this, ui);
        *(void**)(pad + 8) = cGameLoadStateConquer_vtbl;
        cFECustom::careerStartFlag = 0;
    }
};

struct cLoadItemC_2E20 {
    char pad[0x48];
    void* owner;    // 0x48
    cLoadItemC_2E20(void* ui)
    {
        cUIState_cUIState(this, ui);
        *(void**)(pad + 8) = cGameLoadState_vtbl;
        owner = 0;
    }
};

/**
 * Loads the game load screen: creates its UI engine from "data/ui/gl" and pushes the loading state for the race.
 *
 * Calls GrMan's InitTextures (slot 44) with 0x100 and cBE_getInterface (result unused), builds a 0x70-byte UI engine
 * (tag "UIEngine", cUIEngine::cUIEngine) into +0xC, loads "data/ui/gl", gives it SSXApp's Fonts and FELocale and a 0x1C-byte
 * "GLUIInput" input. Then pushes one 0x48-byte state built on cUIState_cUIState:
 * - "cGameLoadStateOutLodge" (vtable cGameLoadStateOutLodge_vtbl, clears gInLodge) when gInLodge is set, or on the career path
 *   (cGamePath kGAMEPATH_WORLDCIRCUIT) in kGAMEMODE_TIMECHALLENGE or kGAMEMODE_PNTSCHALLENGE;
 * - "cGameLoadStateConquer" (cGameLoadStateConquer_vtbl, clears cFECustom::careerStartFlag) on the career path in any
 * other mode;
 * - otherwise "cGameLoadState" (cGameLoadState_vtbl) with this screen as its owner (+0x48), after
 *   cGameLoadScreen::loadTexture(this, 0).
 *
 * Load slot (+0x14) of cGameLoadScreen_vtbl.
 */
void cGameLoadScreen::load()
{
    cPS2GraphicsMan* w = GrMan;
    w->InitTextures(0x100);
    cBE::getBE()->getInterface(0);
    cUIEngine* ui = new ("UIEngine", 0x100, 0) cUIEngine;
    mpUI = ui;
    ui->loadFile("data/ui/gl");
    mpUI->mpFontInterface = SSXApp->Fonts;
    mpUI->mpLocaleInterface = (cUILocaleInterface*)SSXApp->FELocale;
#if RETAIL_VTABLES
    sNode_2E20* n = (sNode_2E20*)operator new(0x1C, "GLUIInput", 0x100, 0);
    n->mPadNum = 0;
    n->vtbl = cFEInput_vtbl;
    n->mpInput = 0;
    n->mbKeyReady = 0;
    n->miVKey = 0;
    n->miAsciiKey = 0;
    mpUI->mpInput = (cUIInput*)n;
#else
    mpUI->mpInput = new ("GLUIInput", 0x100, 0) cFEInput;
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
    void* item;
    if (gInLodge == 0) {
        cBERaceDB* newRace = &cBENewRaceInterface_newRace;
        if (newRace->cGamePath != kGAMEPATH_WORLDCIRCUIT)
            goto other;
        if (newRace->cGameMode == kGAMEMODE_TIMECHALLENGE)
            goto makeA;
        if (newRace->cGameMode != kGAMEMODE_PNTSCHALLENGE)
            goto other;
    }
makeA:
    item = new ("cGameLoadStateOutLodge", 0, 0) cLoadItemA_2E20(mpUI);
    goto done;
other:
    {
        cBERaceDB* raceDB = &cBENewRaceInterface_newRace;
        int x = 0;
        if (raceDB->cGamePath == kGAMEPATH_WORLDCIRCUIT) {
            int notMode5 = raceDB->cGameMode != kGAMEMODE_TIMECHALLENGE;
            if (notMode5)
                x = raceDB->cGameMode != kGAMEMODE_PNTSCHALLENGE;
        }
        if (x) {
            item = new ("cGameLoadStateConquer", 0, 0) cLoadItemB_2E20(mpUI);
        } else {
            cLoadItemC_2E20* loadState = new ("cGameLoadState", 0, 0) cLoadItemC_2E20(mpUI);
            item = loadState;
            loadState->owner = ((void*)this);
            cGameLoadScreen_loadTexture_2E20(this, 0);
        }
    }
done:
#else
    cBERaceDB* raceDB = &cBENewRaceInterface_newRace;
    bool careerPath = raceDB->cGamePath == kGAMEPATH_WORLDCIRCUIT;
    bool challenge = raceDB->cGameMode == kGAMEMODE_TIMECHALLENGE || raceDB->cGameMode == kGAMEMODE_PNTSCHALLENGE;
    cUIState* item;
    if (gInLodge != 0 || (careerPath && challenge)) {
        item = new ("cGameLoadStateOutLodge", 0, 0) cGameLoadStateOutLodge(mpUI);
        gInLodge = 0;
    } else if (careerPath) {
        item = new ("cGameLoadStateConquer", 0, 0) cGameLoadStateConquer(mpUI);
        cFECustom::careerStartFlag = 0;
    } else {
        cGameLoadState* loadState = new ("cGameLoadState", 0, 0) cGameLoadState(mpUI);
        loadState->mpParentModule = this;
        item = loadState;
        cGameLoadScreen_loadTexture_2E20(this, 0);
    }
#endif /* RETAIL_VTABLES */
    mpUI->mStateStack.push((cUIState*)item);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loadTexture__15cGameLoadScreen);
#ifdef SKIP_ASM
#include "bx/bigfile.h"
extern "C" char* FILE_loadpackz(const char* name, int flags);
extern char* str_at_plus_J[];

static inline int loadTex_3048(char* data, const char* name)
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    return ps2GraphicsMan->AddTexture((const SHAPE*)(data + *(int*)(data + 0x14)), name, 0, 1, -1);
}

/**
 * Loads the game load screen's picture: both players' character pictures online, the course picture
 * otherwise.
 *
 * On the online game path (newRace.cGamePath == kGAMEPATH_MULTIPLAYER) it loads "|<character>_small_flat.ssh" for each
 * player from data/ui/charpic.big as "CharaPics" into +0x10 and +0x14; otherwise "|<location>.ssh" for the race's
 * location (0 when above 16) from data/ui/courspic.big as "coursePics" into +0x10.
 *
 * Textures go through GrMan's slot 46, the file data is freed and the big file closed. On Tour's version also
 * takes a state argument.
 */
void cGameLoadScreen::loadTexture()
{
    char name[0x70];
    if (PC_HOOK_HANDLED(game_load_pictures, this))  // PC: online, pc/ui's loading screen shows its own (pc/hub)
        return;
    cBENewPlayerInterface* plr = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBENewRaceInterface* fe = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        cBigFile bf("data/ui/charpic.big", 0x100);
        int* slot = (int*)(&mTexID[0]);
        for (int i = 0; i < 2; i++) {
            sprintf(name, "|%s%s.ssh", cFELoadScreen::riderNameTable[plr->getPlayerCharID(i != 0)],
                    cFELoadScreen::smallFlatSuffix);
            char* data = FILE_loadpackz(name, 0x3000100);
            *slot = loadTex_3048(data, "CharaPics");
            if (data != 0)
                cMemMan_free(data);
            slot++;
        }
    } else {
        cBigFile bf("data/ui/courspic.big", 0x100);
        signed char n = fe->getLocationID();
        if (n > 16)
            n = 0;
        sprintf(name, "|%s.ssh", str_at_plus_J[n]);
        char* data = FILE_loadpackz(name, 0x3000100);
        mTexID[0] = loadTex_3048(data, "coursePics");
        if (data != 0)
            cMemMan_free(data);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", gainFocus__15cGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Starts the game load screen: uploads textures, starts the game load, turns off depth fog and clears to black.
 *
 * Calls cGraphicsMan::UploadTextures and cSSXApp::startGameLoad(SSXApp), clears cDepthFog::m_Enable, sets the clear
 * colour (0, 0, 0) (SetScreenClearColour, slot 15) and calls cSSXAudio::StartLoadingLoop on the audio
 * (cAudioInterface::bxAudio). GainFocus slot (+0x2C) of cGameLoadScreen_vtbl.
 */
void cGameLoadScreen::gainFocus()
{
    GrMan->UploadTextures();
    SSXApp->startGameLoad();
    // Storing through a pointer keeps the store ahead of the reload of GrMan.
    int* fogEnable = &cDepthFog::m_Enable;
    *fogEnable = 0;
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    cAudioInterface::bxAudio()->StartLoadingLoop();
}
#endif

extern "C" void* loseFocus__11cLoadScreen(void* self);

//100%
INCLUDE_ASM("main/loadscreens", loseFocus__15cGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Lets the game load screen lose focus: returns whether cLoadScreen::loseFocus returns non-zero.
 *
 * LoseFocus slot (+0x24) of cGameLoadScreen_vtbl.
 *
 * @return true when cLoadScreen::loseFocus does
 */
bool cGameLoadScreen::loseFocus()
{
    if (PC_HOOK_HANDLED(game_load_hold, this))  // PC: online, held until the race server's go (pc/hub/hubload.cpp)
        return false;
    return (loseFocus__11cLoadScreen(this) != 0);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", purge__15cGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Purges the game load screen: flushes the renderer, destroys the UI engine, removes its two textures and purges
 * textures.
 *
 * Calls GrMan's FlushRenderer (slot 19), deletes the UI engine mpUI when set (the pointer is not cleared), removes each
 * non-zero texture id of the pair at +0x10 (RemoveTexture, slot 50), calls cGraphicsMan::PurgeTextures and
 * cSSXAudio::StopLoadingLoop(audio, 1.0) on the audio (cAudioInterface::bxAudio). Purge slot (+0x1C) of
 * cGameLoadScreen_vtbl.
 */
void cGameLoadScreen::purge()
{
    GrMan->FlushRenderer();
    delete mpUI;
    int i;
    for (i = 0; i < 2; i++) {
        int textureId = mTexID[i];
        if (textureId != 0) {
            GrMan->RemoveTexture(textureId);
        }
    }
    GrMan->PurgeTextures();
    cAudioInterface::bxAudio()->StopLoadingLoop(1.0f);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__15cGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Renders the game load screen once the renderer is ready: the UI engine unless the fade covers the screen, then the
 * frame.
 *
 * Same body as cStartScreen::render (IsRenderReady, cFadeScreen::drawFade, cUIEngine::render2D on +0xC, DrawFrame). Render slot (+0x3C) of
 * cGameLoadScreen_vtbl.
 *
 * @return true when a frame was drawn
 */
bool cGameLoadScreen::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    if (!drawFade()) {
        if (!PC_HOOK_HANDLED(game_load_2d, this))   // PC: online, pc/ui's loading screen instead (pc/hub/hubload.cpp)
            mpUI->render2D();
    }
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__15cGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Updates the game load screen: updates the UI engine (cUIEngine::update on +0xC), then runs the load-screen update
 * (cLoadScreen::update).
 *
 * Update slot (+0x34) of cGameLoadScreen_vtbl.
 */
void cGameLoadScreen::update()
{
    mpUI->update();
    cLoadScreen::update();
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", load__13cFELoadScreen);
#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self, void* engine);
extern "C" void loadTexture__13cFELoadScreeni(cFELoadScreen* self, int type);




static inline char* newScreenA_233438(void* self)
{
#if RETAIL_VTABLES
    char* p = (char*)cMemMan_alloc(0x48, "cFELoadStateInLodge", 0, 0);
    cUIState_cUIState(p, *(void**)((char*)self + 0xC));
    *(void***)(p + 8) = cFELoadStateInLodge_vtbl;
    return p;
#else
    cFELoadScreen* screen = (cFELoadScreen*)self;
    return (char*)new (cMemMan_alloc(sizeof(cFELoadStateInLodge), "cFELoadStateInLodge", 0, 0)) cFELoadStateInLodge(
            screen->mpUI);
#endif /* RETAIL_VTABLES */
}

static inline char* newScreenB_233438(void* self)
{
#if RETAIL_VTABLES
    cFELoadHintState* p = (cFELoadHintState*)cMemMan_alloc(0x4C, "cFELoadHintState", 0, 0);
    cUIState_cUIState(p, *(void**)((char*)self + 0xC));
    p->mpParentModule = 0;
    VPTR_OF(cListNode, p) = cFELoadHintState_vtbl;
    return ((char*)p);
#else
    cFELoadScreen* screen = (cFELoadScreen*)self;
    return (char*)new (cMemMan_alloc(sizeof(cFELoadHintState), "cFELoadHintState", 0, 0)) cFELoadHintState(
            screen->mpUI);
#endif /* RETAIL_VTABLES */
}

static inline char* newScreenC_233438(void* self)
{
#if RETAIL_VTABLES
    cFELoadState* p = (cFELoadState*)cMemMan_alloc(0x4C, "cFELoadState", 0, 0);
    cUIState_cUIState(p, *(void**)((char*)self + 0xC));
    p->mpParentModule = 0;
    VPTR_OF(cListNode, p) = cFELoadState_vtbl;
    return ((char*)p);
#else
    cFELoadScreen* screen = (cFELoadScreen*)self;
    return (char*)new (cMemMan_alloc(sizeof(cFELoadState), "cFELoadState", 0, 0)) cFELoadState(screen->mpUI);
#endif /* RETAIL_VTABLES */
}


/**
 * Loads the loading screen's UI and pushes the right loading state.
 *
 * Calls the graphics manager's slot 44 with 0x100, creates a UI engine loaded from "data/ui/fl" with the
 * app's fonts and locale and a cFEInput, then pushes cFELoadStateInLodge when cRealFE::mStartState is 0x27 (going to
 * the lodge), cFELoadHintState when results are not locked or the game path is 0, else cFELoadState; the last
 * two get this screen as parent and a texture (cFELoadScreen::loadTexture with 1 or 2). SplashTexID (+0x18) becomes -1.
 */
void cFELoadScreen::load()
{
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->InitTextures(0x100);
    }
    cUIEngine* eng = new ("UIEngine", 0x100, 0) cUIEngine;
    mpUI = eng;
    eng->loadFile("data/ui/fl");
    mpUI->mpFontInterface = SSXApp->Fonts;
    mpUI->mpLocaleInterface = (cUILocaleInterface*)SSXApp->FELocale;
    {
#if RETAIL_VTABLES
        cFEInput* feInput = (cFEInput*)operator new(sizeof(cFEInput), "FLUIInput", 0x100, 0);
        feInput->mPadNum = 0;
        VPTR_OF(cUIInput, feInput) = cFEInput_vtbl;
        feInput->mpInput = 0;
        feInput->mbKeyReady = 0;
        feInput->miVKey = 0;
        feInput->miAsciiKey = 0;
#else
        cFEInput* feInput = new ("FLUIInput", 0x100, 0) cFEInput;
#endif /* RETAIL_VTABLES */
        mpUI->mpInput = feInput;
    }
    cGameModeMan* gm = SSXApp->GameModeMan;
    cBE::getBE()->getInterface(0);
    char* screen;
    if (cRealFE::mStartState == 39) {
        screen = newScreenA_233438(this);
    } else if (gm->bAreResultsLocked == 0 || cBENewRaceInterface_newRace.cGamePath == 0) {
        screen = newScreenB_233438(this);
        *(void**)(screen + 0x48) = ((void*)this);
        loadTexture(1);
    } else {
        screen = newScreenC_233438(this);
        *(void**)(screen + 0x48) = ((void*)this);
        loadTexture(2);
    }
    mpUI->mStateStack.push((cUIState*)screen);
    SplashTexID = -1;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", loadTexture__13cFELoadScreeni);
#ifdef SKIP_ASM
#include "bx/bigfile.h"
#include "replay/bxreplayframe.h"
extern "C" char* FILE_loadpackz(const char* name, int flags);


static inline int loadTex_3640(char* data, const char* name)
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    return ps2GraphicsMan->AddTexture((const SHAPE*)(data + *(int*)(data + 0x14)), name, 0, 1, -1);
}

/**
 * Loads the character portrait textures for the load screen from "data/ui/charpic.big".
 *
 * Opens the big file (memory class 0x100) for the duration. Type 1 loads one portrait into +0x10: in a
 * network game (cBENetworkInterface_networkOpt.bIsNetworkGame) rider 0's character when hosting (bIsHost) and rider 1's
 * otherwise, else the first human rider's character (cBENewPlayerInterface::getRiderCharID()). Type 2, only when the
 * game path (newRace.cGamePath) is 2 (online), loads players 0 and 1's characters
 * (cBENewPlayerInterface::getPlayerCharID()) into +0x10 and +0x14. Each file is "%s%s.ssh" of the character's name
 * cFELoadScreen::riderNameTable[id] and a suffix (cFELoadScreen::flatSuffix, "_flat", for type 1;
 * cFELoadScreen::smallFlatSuffix for type 2), loaded with FILE_loadpackz()
 * and uploaded through the graphics manager's slot 46 (cPS2GraphicsMan::AddTexture) as "CharaPics"; the file buffer is then freed.
 * cFELoadScreen::load() calls it with 1 or 2 depending on the screen it pushes.
 *
 * @param type  1 for the single-player portrait, 2 for the two online players' portraits
 */
void cFELoadScreen::loadTexture(int type)
{
    char name[0x70];
    cBENewPlayerInterface* plr = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBE::getBE()->getInterface(0);
    cBigFile bf("data/ui/charpic.big", 0x100);
    if (type == 1) {
        const char* fmt = "|%s%s.ssh";
        SSXApp->BE->getInterface(7);
        tBENetworkDB* opt = ((&cBENetworkInterface_networkOpt));
        if (opt->bIsNetworkGame != 0) {
            if (opt->bIsHost != 0) {
                sprintf(name, fmt, cFELoadScreen::riderNameTable[plr->getRiderCharID(0)], cFELoadScreen::flatSuffix);
            } else {
                sprintf(name, fmt, cFELoadScreen::riderNameTable[plr->getRiderCharID(1)], cFELoadScreen::flatSuffix);
            }
        } else {
            sprintf(name, fmt, cFELoadScreen::riderNameTable[plr->getRiderCharID(plr->getHumanRider(false))],
                    cFELoadScreen::flatSuffix);
        }
        char* data = FILE_loadpackz(name, 0x3000100);
        mTexID[0] = loadTex_3640(data, "CharaPics");
        if (data != 0)
            cMemMan_free(data);
    } else if (type == 2 && cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        int* slot = (int*)(&mTexID[0]);
        for (int i = 0; i < 2; i++) {
            sprintf(name, "|%s%s.ssh", cFELoadScreen::riderNameTable[plr->getPlayerCharID(i)],
                    cFELoadScreen::smallFlatSuffix);
            char* data = FILE_loadpackz(name, 0x3000100);
            *slot = loadTex_3640(data, "CharaPics");
            if (data != 0)
                cMemMan_free(data);
            slot++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", gainFocus__13cFELoadScreen);
#ifdef SKIP_ASM
/**
 * Starts loading the front end when the load screen gains focus.
 *
 * Uploads the textures (cGraphicsMan::UploadTextures()), starts the front-end load (cSSXApp::startFELoad()), turns
 * depth fog off, sets the graphics manager's clear colour to black (slot 15 with (0, 0, 0)) and calls
 * cSSXAudio::StartLoadingLoop on the audio object. The object itself is not used, so the C takes no arguments.
 */
void cFELoadScreen::gainFocus()
{
    GrMan->UploadTextures();
    SSXApp->startFELoad();
    // Storing through a pointer keeps the store ahead of the reload of GrMan.
    int* fogEnable = &cDepthFog::m_Enable;
    *fogEnable = 0;
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    cAudioInterface::bxAudio()->StartLoadingLoop();
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", purge__13cFELoadScreen);
#ifdef SKIP_ASM
/**
 * Unloads the front-end load screen's textures and UI object.
 *
 * Flushes the renderer (graphics manager slot 19), removes SplashTexID when it is >= 0 (slot 50, RemoveTexture),
 * deletes the UI engine mpUI, removes the two mTexID ids when non-zero, purges the textures
 * (cGraphicsMan::PurgeTextures()) and calls cSSXAudio::StopLoadingLoop on the audio object with 1.0.
 */
void cFELoadScreen::purge()
{
    GrMan->FlushRenderer();
    int id = SplashTexID;
    if (id >= 0) {
        GrMan->RemoveTexture(id);
    }
    delete mpUI;
    int i;
    for (i = 0; i < 2; i++) {
        int textureId = mTexID[i];
        if (textureId != 0) {
            GrMan->RemoveTexture(textureId);
        }
    }
    GrMan->PurgeTextures();
    cAudioInterface::bxAudio()->StopLoadingLoop(1.0f);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", render__13cFELoadScreen);
#ifdef SKIP_ASM
/**
 * Draws the front-end load screen.
 *
 * Returns 0 when the graphics manager's slot 17 (IsRenderReady) says no. Unless cFadeScreen::drawFade (the base fade) draws
 * this frame, the UI object at +0xC is drawn (cUIEngine::render2D); then the frame is flipped (slot 20) and 1 returned.
 *
 * @return true when a frame was drawn, false when the renderer was not ready
 */
bool cFELoadScreen::render()
{
    cPS2GraphicsMan* graphicsMan = GrMan;
    if (graphicsMan->IsRenderReady() == 0) {
        return false;
    }
    if (!drawFade()) {
        if (!PC_HOOK_HANDLED(fe_load_2d, this)) // PC: after an online race, pc/ui's results (pc/hub/hubreturn.cpp)
            mpUI->render2D();
    }
    graphicsMan = (cPS2GraphicsMan*)GrMan;
    graphicsMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens", update__13cFELoadScreen);
#ifdef SKIP_ASM
/**
 * Per-frame update of the front-end load screen: updates its UI object (+0xC, cUIEngine::update), then runs the base
 * update cLoadScreen::update (which calls cFadeScreen::update()).
 */
void cFELoadScreen::update()
{
    mpUI->update();
    cLoadScreen::update();
}
#endif
