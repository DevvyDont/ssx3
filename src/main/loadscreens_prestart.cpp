#include "common.h"
#include "be/beinterface.h"
#include "main/loadindicator.h"
#include "ui/uiengine.h"
#include "vtable.h"
#include "sound/ssxaudio.h"
#include "main/loadscreens.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "render/playerlights.h"
#include "input/padcache.h"
#include "fe/feinput.h"
#include "util/locale.h"
#include "pc_hook.h"
#if !RETAIL_VTABLES
// Host build: the classes constructed for the new-expressions below; the PS2 build calls the constructors by their
// C names.
#include "fe/festatememcard.h"
#include "fe/festateprogressive.h"
#endif /* !RETAIL_VTABLES */

// A tRGB built from its three components (the clear colour the render slots pass to SetScreenClearColour).
struct tRGBInit : tRGB {
    tRGBInit(float r, float g, float b) { R = r; G = g; B = b; }
};

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreStartScreen_update);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" int cPadCache_numButtons(cPadCache* pads, int port);
extern "C" float* cPadCache_buttonValues(cPadCache* pads, int port);
extern cPadCache* PadCache;
extern char str_InitLoadScreen[];
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");



/**
 * Updates the pre-start screen: animates and fades in the load indicator and queues the init load screen.
 *
 * Steps the indicator's phase (cLoadIndicator_update) and raises its fade level (alpha) by 1/12 per frame up to 1.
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
    *fade += 0.0833333358168602f;
    if (*fade > 1.0f) {
        *fade = 1.0f;
    }
    if (SSXApp->LoadingModule == 0) {
        cInitLoadScreen* loadScreen = new (str_InitLoadScreen, 0x100, 0) cInitLoadScreen;
        cAppMan* app = SSXApp;
        nextscreen = loadScreen;
        app->setNextModule(loadScreen);
    }
    progressivetimer += 0.01666666753590107f;
    if (PadCache->NumPadDevices > 0) {
        progressivetimer += 0.15000000596046448f;
        if (cPadCache_numButtons(PadCache, 0) >= 11) {
            if (cPadCache_buttonValues(PadCache, 0)[8] != 0.0f && cPadCache_buttonValues(PadCache, 0)[10] != 0.0f) {
                nextscreen->progressive = 1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreStartScreen_render);
#ifdef SKIP_ASM
extern "C" void cLoadIndicator_render(void* a);

/**
 * Renders the pre-start screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Returns false without drawing while GrMan's IsRenderReady (slot 17) is 0. Otherwise sets the clear colour to (0, 0,
 * 0) (SetScreenClearColour, slot 15), draws SSXApp's load indicator (cLoadIndicator_render) and the frame (DrawFrame,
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
    cLoadIndicator_render(SSXApp->LoadIndicator);
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreStartScreen_loseFocus);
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
INCLUDE_ASM("main/loadscreens_prestart", _$_15cInitLoadScreen);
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
INCLUDE_ASM("main/loadscreens_prestart", cInitLoadScreen_load);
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
INCLUDE_ASM("main/loadscreens_prestart", cInitLoadScreen_update);
#ifdef SKIP_ASM
extern char str_StartScreen[];

/**
 * Updates the initial load screen: animates and fades the load indicator, then queues the start screen.
 *
 * Steps the indicator's phase (cLoadIndicator_update); its alpha (SSXApp's load indicator + 0x4) falls by 1/12 per
 * frame while the ending flag (+0x8) is set and rises otherwise, clamped to [0, 1]. When no next module is queued
 * (SSXApp + 0x4), creates a start screen (0x1C bytes, tag "StartScreen") of type eStartScreen_Progressive when the
 * progressive flag (+0x4) is set, otherwise eStartScreen_Legal, and queues it with cAppMan_setNextModule. Update slot
 * (+0x34) of cInitLoadScreen_vtbl.
 */
void cInitLoadScreen::update()
{
    SSXApp->LoadIndicator->update();
    if (ending != 0) {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade -= 0.0833333358168602f;
        if (*fade < 0.0f) {
            *fade = 0.0f;
        }
    } else {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade += 0.0833333358168602f;
        if (*fade > 1.0f) {
            *fade = 1.0f;
        }
    }
    if (SSXApp->LoadingModule == 0) {
        SSXApp->setNextModule(new (str_StartScreen, 0x100, 0)
            cStartScreen(progressive ? cStartScreen::eStartScreen_Progressive : cStartScreen::eStartScreen_Legal));
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cInitLoadScreen_render);
#ifdef SKIP_ASM
extern "C" void cLoadIndicator_render(void* a);

/**
 * Renders the initial load screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Same body as cPreStartScreen_render: IsRenderReady (slot 17), SetScreenClearColour (slot 15) with (0, 0, 0), the load
 * indicator (cLoadIndicator_render) and DrawFrame (slot 20). Render slot (+0x3C) of cInitLoadScreen_vtbl.
 *
 * @return true when a frame was drawn
 */
bool cInitLoadScreen::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    cLoadIndicator_render(SSXApp->LoadIndicator);
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cInitLoadScreen_loseFocus);
#ifdef SKIP_ASM
struct sLoadScreen2326D8 {
    int f0;
    int f4;
    int done;
};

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
INCLUDE_ASM("main/loadscreens_prestart", cPreGameLoadScreen_load__FPv);
#ifdef SKIP_ASM
/**
 * Loads nothing: the pre-game load screen has no data of its own (empty, as in On Tour).
 */
void cPreGameLoadScreen::load()
{
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreFELoadScreen_load__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the load slot (+0x14) of cPreFELoadScreen_vtbl, the pre-front-end load screen's vtable.
 */
void cPreFELoadScreen::load()
{
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreGameLoadScreen_cPreGameLoadScreen__FPv);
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
INCLUDE_ASM("main/loadscreens_prestart", cPreFELoadScreen_cPreFELoadScreen__FPv);
#ifdef SKIP_ASM
/**
 * Constructs the pre-front-end load screen: clears the ending flag (+0x4) and stores the vtable cPreFELoadScreen_vtbl.
 *
 * cFECustom_getNextState, cGame_exit and cDebugMenuScreen_update build it when they go back to the front end.
 */
cPreFELoadScreen::cPreFELoadScreen()
{
    ending = 0;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", _$_18cPreGameLoadScreen);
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
INCLUDE_ASM("main/loadscreens_prestart", _$_16cPreFELoadScreen);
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
INCLUDE_ASM("main/loadscreens_prestart", cPreGameLoadScreen_loseFocus);
#ifdef SKIP_ASM
struct sLoadScreen2327B0 {
    int f0;
    int done;
};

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
INCLUDE_ASM("main/loadscreens_prestart", cPreFELoadScreen_loseFocus);
#ifdef SKIP_ASM
struct sLoadScreen2327E8 {
    int f0;
    int done;
};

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
INCLUDE_ASM("main/loadscreens_prestart", cPreGameLoadScreen_render);
#ifdef SKIP_ASM
extern "C" void cLoadIndicator_render(void* a);

/**
 * Renders the pre-game load screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Same body as cPreStartScreen_render (IsRenderReady, SetScreenClearColour (0, 0, 0), cLoadIndicator_render, DrawFrame). Render slot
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
    cLoadIndicator_render(SSXApp->LoadIndicator);
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreFELoadScreen_render);
#ifdef SKIP_ASM
extern "C" void cLoadIndicator_render(void* a);

/**
 * Renders the pre-front-end load screen: clears to black and draws the load indicator once the renderer is ready.
 *
 * Same body as cPreStartScreen_render (IsRenderReady, SetScreenClearColour (0, 0, 0), cLoadIndicator_render, DrawFrame). Render slot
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
        cLoadIndicator_render(SSXApp->LoadIndicator);
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreGameLoadScreen_update);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
struct cAppMan;
void cAppMan_setNextModule(cAppMan* self, unsigned int module) __asm__("cAppMan_setNextModule__FP7cAppManUi");
extern char str_cGameLoadScreen[];

/**
 * Updates the pre-game load screen: animates and fades the load indicator, then queues the game load screen.
 *
 * Steps the indicator's phase (cLoadIndicator_update); its alpha falls by 1/12 per frame while the ending flag is set
 * and rises otherwise, clamped to [0, 1]. When no next module is queued (SSXApp's LoadingModule), allocates 0x18 bytes
 * tagged "cGameLoadScreen", builds the fade base (cFadeScreen_cFadeScreen), stores cGameLoadScreen_vtbl, clears mpUI
 * and both mTexID and queues it with cAppMan_setNextModule. Update slot (+0x34) of cPreGameLoadScreen_vtbl.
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
        *fade -= 0.0833333358168602f;
        if (*fade < 0.0f) {
            *fade = 0.0f;
        }
    } else {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade += 0.0833333358168602f;
        if (*fade > 1.0f) {
            *fade = 1.0f;
        }
    }
    if (SSXApp->LoadingModule == 0) {
        // ORIGINAL-PTR: the retail symbol cAppMan_setNextModule__FP7cAppManUi mangles the module parameter as unsigned
        // int, so the original held the new module as that integer too
        endingThenModule = (unsigned int)new (str_cGameLoadScreen, 0x100, 0) cGameLoadScreen;
        cAppMan_setNextModule((cAppMan*)SSXApp, endingThenModule);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cPreFELoadScreen_update);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
void cAppMan_setNextModule(cAppMan* self, unsigned int module) __asm__("cAppMan_setNextModule__FP7cAppManUi");
extern char str_FELoad[];

/**
 * Updates the pre-front-end load screen: animates and fades the load indicator and queues the front-end load.
 *
 * Steps the indicator's phase (cLoadIndicator_update); its fade level (alpha) falls by 1/12 per frame while the
 * ending flag is set and rises otherwise. When no next module is queued it creates a cFELoadScreen ("FELoad",
 * 0x1C bytes; mpUI and both mTexID cleared) and queues it.
 */
// Same shape as cPreGameLoadScreen_update (see the note there): exceptions enabled for this unit, `endingThenModule`
// reused.
void cPreFELoadScreen::update()
{
    int endingThenModule;
    SSXApp->LoadIndicator->update();
    endingThenModule = ending != 0;
    if (endingThenModule) {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade -= 0.0833333358168602f;
        if (*fade < 0.0f) {
            *fade = 0.0f;
        }
    } else {
        float* fade = (float*)(&SSXApp->LoadIndicator->alpha);
        *fade += 0.0833333358168602f;
        if (*fade > 1.0f) {
            *fade = 1.0f;
        }
    }
    if (SSXApp->LoadingModule == 0) {
        // ORIGINAL-PTR: the retail symbol cAppMan_setNextModule__FP7cAppManUi mangles the module parameter as unsigned
        // int, so the original held the new module as that integer too
        endingThenModule = (unsigned int)new (str_FELoad, 0x100, 0) cFELoadScreen;
        cAppMan_setNextModule((cAppMan*)SSXApp, endingThenModule);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cStartScreen_cStartScreen);
#ifdef SKIP_ASM

/**
 * Constructs a start screen of a type: its inline cLoadScreen base builds the fade base (cFadeScreen_cFadeScreen) and
 * clears the UI engine pointer (+0xC); then it stores the vtable cStartScreen_vtbl and the type (+0x18).
 *
 * cInitLoadScreen's update (cInitLoadScreen_update) builds it with type 2 (progressive) or 0.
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
INCLUDE_ASM("main/loadscreens_prestart", cStartScreen_load);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
// malloc-like allocation (gcc treats operator new results as unaliased)
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" int cUIEngine_loadFile(void* ui, const char* name);
extern "C" void* cFEStateMemCard_cFEStateMemCard1(void* p, void* ui);
extern "C" void* cUIState_cUIState(void* self, void* engine);
extern "C" void cUIStateStack_push(void* list, void* item);
extern char str_UIEngine_b[];
extern char str_data_ui_su[];
extern char str_GLUIInput[];
extern char str_cFEStateMemCard[];
extern char str_cFEStateProgressive[];
extern void* cFEInput_vtbl[];
extern void* cFEStateProgressive_vtbl[];


/**
 * Loads the start screen: creates its UI engine from "data/ui/su" and pushes the memory card or progressive-scan state.
 *
 * Calls GrMan's InitTextures (slot 44) with 0x100, builds a 0x70-byte UI engine (tag "UIEngine") into mpUI, loads
 * "data/ui/su" (cUIEngine_loadFile), gives it SSXApp's FELocale (mpLocaleInterface) and Fonts (mpFontInterface) and a
 * new 0x1C-byte cFEInput (tag "GLUIInput", vtable cFEInput_vtbl, fields cleared) as its mpInput. Type
 * (meStartScreen_type) eStartScreen_Legal pushes a cFEStateMemCard (584 bytes, cFEStateMemCard_cFEStateMemCard1);
 * eStartScreen_Progressive pushes a 72-byte "cFEStateProgressive" (cUIState base cUIState_cUIState, vtable
 * cFEStateProgressive_vtbl); any other type pushes nothing. Load slot (+0x14) of cStartScreen_vtbl.
 */
void cStartScreen::load()
{
    GrMan->InitTextures(0x100);
    cUIEngine* ui = new (str_UIEngine_b, 0x100, 0) cUIEngine;
    mpUI = ui;
    cUIEngine_loadFile(ui, str_data_ui_su);
    mpUI->mpLocaleInterface = SSXApp->FELocale;
#if RETAIL_VTABLES
    cFEInput* input = (cFEInput*)operator new(0x1C, str_GLUIInput, 0x100, 0);
    input->mPadNum = 0;
    VPTR_OF(cUIInput, input) = cFEInput_vtbl;
    input->mpInput = 0;
    input->mbKeyReady = 0;
    input->miVKey = 0;
    input->miAsciiKey = 0;
#else
    cFEInput* input = new (str_GLUIInput, 0x100, 0) cFEInput;
#endif /* RETAIL_VTABLES */
    mpUI->mpInput = input;
    mpUI->mpFontInterface = SSXApp->Fonts;
    int mode = meStartScreen_type;
    if (mode == eStartScreen_Legal) {
#if RETAIL_VTABLES
        void* item = cFEStateMemCard_cFEStateMemCard1(operator new(584, str_cFEStateMemCard, 0, 0), mpUI);
#else
        void* item = new (str_cFEStateMemCard, 0, 0) cFEStateMemCard(mpUI);
#endif /* RETAIL_VTABLES */
        cUIStateStack_push(&mpUI->mStateStack, item);
    } else if (mode == eStartScreen_Progressive) {
#if RETAIL_VTABLES
        cUIState* progressiveState = (cUIState*)operator new(72, str_cFEStateProgressive, 0, 0);
        cUIState_cUIState(progressiveState, mpUI);
        VPTR_OF(cListNode, progressiveState) = cFEStateProgressive_vtbl;
#else
        cUIState* progressiveState = new (str_cFEStateProgressive, 0, 0) cFEStateProgressive(mpUI);
#endif /* RETAIL_VTABLES */
        cUIStateStack_push(&mpUI->mStateStack, progressiveState);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cStartScreen_gainFocus);
#ifdef SKIP_ASM
extern int cDepthFog_m_Enable;
extern int cScreenTint_m_Enable;
extern int cLightGlow_m_Enable;
extern "C" void cGraphicsMan_UploadTextures(void* g);


// Clearing through a pointer keeps the stores ahead of the reload of GrMan.
static inline void clear_2C98(int* p)
{
    *p = 0;
}

/**
 * Starts the start screen: uploads textures, resets the display tick count (+0x14) and turns off depth fog, screen tint
 * and light glow.
 *
 * Calls cGraphicsMan_UploadTextures, clears cDepthFog_m_Enable, cScreenTint_m_Enable and cLightGlow_m_Enable and sets
 * the clear colour to (0, 0, 0) (SetScreenClearColour, slot 15). GainFocus slot (+0x2C) of cStartScreen_vtbl.
 */
void cStartScreen::gainFocus()
{
    cGraphicsMan_UploadTextures(GrMan);
    DisplayTicks = 0;
    clear_2C98(&cDepthFog_m_Enable);
    clear_2C98(&cScreenTint_m_Enable);
    clear_2C98(&cLightGlow_m_Enable);
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
}
#endif


//100%
INCLUDE_ASM("main/loadscreens_prestart", cStartScreen_loseFocus__FPv);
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
INCLUDE_ASM("main/loadscreens_prestart", cStartScreen_update);
#ifdef SKIP_ASM
extern "C" void cUIEngine_update(void*);

/**
 * Updates the start screen: runs the load-screen update (cLoadScreen::update), updates the UI engine (cUIEngine_update
 * on +0xC) and counts a display tick (+0x14).
 *
 * Update slot (+0x34) of cStartScreen_vtbl.
 */
void cStartScreen::update()
{
    cLoadScreen::update();
    cUIEngine_update(mpUI);
    (DisplayTicks)++;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cStartScreen_purge);
#ifdef SKIP_ASM
extern "C" void cGraphicsMan_PurgeTextures(void* world);

/**
 * Purges the start screen: flushes the renderer, destroys the UI engine and purges textures.
 *
 * Calls GrMan's FlushRenderer (slot 19), deletes the UI engine mpUI when set, clears the pointer and calls
 * cGraphicsMan_PurgeTextures. Purge slot (+0x1C) of cStartScreen_vtbl.
 */
void cStartScreen::purge()
{
    GrMan->FlushRenderer();
    delete mpUI;
    mpUI = 0;
    cGraphicsMan_PurgeTextures(GrMan);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cStartScreen_render);
#ifdef SKIP_ASM
extern "C" void cUIEngine_render2D(void* obj);

/**
 * Renders the start screen once the renderer is ready: the UI engine unless the fade covers the screen, then the frame.
 *
 * Returns false while GrMan's IsRenderReady (slot 17) is 0. Otherwise draws the fade (cFadeScreen_drawFade) and, when
 * it is not fully opaque, the UI engine (cUIEngine_render2D on +0xC), then DrawFrame (slot 20). Render slot (+0x3C) of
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
        cUIEngine_render2D(mpUI);
    }
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cGameLoadScreen_load);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cBE_getBE();
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
// malloc-like allocation (gcc treats operator new results as unaliased)
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" int cUIEngine_loadFile(void* ui, const char* name);
extern "C" void* cUIState_cUIState(void* self, void* engine);
extern "C" void cUIStateStack_push(void* list, void* item);
// PORT: cGameLoadScreen_loadTexture takes (self) but this caller passes (self, 0).
extern "C" void cGameLoadScreen_loadTexture_2E20(void* self, int a1) __asm__("cGameLoadScreen_loadTexture");
extern int gInLodge;
extern int cFECustom_careerStartFlag;
extern char str_UIEngine_b[];
extern char str_data_ui_gl[];
extern char str_GLUIInput[];
extern char str_cGameLoadStateOutLodge[];
extern char str_cGameLoadStateConquer[];
extern char str_cGameLoadState[];
extern void* cFEInput_vtbl[];
extern char cGameLoadStateOutLodge_vtbl[];
extern char cGameLoadStateConquer_vtbl[];
extern char cGameLoadState_vtbl[];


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
        cFECustom_careerStartFlag = 0;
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
 * (tag "UIEngine", cUIEngine_cUIEngine) into +0xC, loads "data/ui/gl", gives it SSXApp's Fonts and FELocale and a 0x1C-byte
 * "GLUIInput" input. Then pushes one 0x48-byte state built on cUIState_cUIState:
 * - "cGameLoadStateOutLodge" (vtable cGameLoadStateOutLodge_vtbl, clears gInLodge) when gInLodge is set, or on the career path
 *   (cGamePath kGAMEPATH_WORLDCIRCUIT) in kGAMEMODE_TIMECHALLENGE or kGAMEMODE_PNTSCHALLENGE;
 * - "cGameLoadStateConquer" (cGameLoadStateConquer_vtbl, clears cFECustom_careerStartFlag) on the career path in any other mode;
 * - otherwise "cGameLoadState" (cGameLoadState_vtbl) with this screen as its owner (+0x48), after
 *   cGameLoadScreen_loadTexture(this, 0).
 *
 * Load slot (+0x14) of cGameLoadScreen_vtbl.
 */
void cGameLoadScreen::load()
{
    cPS2GraphicsMan* w = GrMan;
    w->InitTextures(0x100);
    cBE_getInterface_Fv(cBE_getBE(), 0);
    cUIEngine* ui = new (str_UIEngine_b, 0x100, 0) cUIEngine;
    mpUI = ui;
    cUIEngine_loadFile(ui, str_data_ui_gl);
    mpUI->mpFontInterface = SSXApp->Fonts;
    mpUI->mpLocaleInterface = (cUILocaleInterface*)SSXApp->FELocale;
#if RETAIL_VTABLES
    sNode_2E20* n = (sNode_2E20*)operator new(0x1C, str_GLUIInput, 0x100, 0);
    n->mPadNum = 0;
    n->vtbl = cFEInput_vtbl;
    n->mpInput = 0;
    n->mbKeyReady = 0;
    n->miVKey = 0;
    n->miAsciiKey = 0;
    mpUI->mpInput = (cUIInput*)n;
#else
    mpUI->mpInput = new (str_GLUIInput, 0x100, 0) cFEInput;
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
    item = new (str_cGameLoadStateOutLodge, 0, 0) cLoadItemA_2E20(mpUI);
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
            item = new (str_cGameLoadStateConquer, 0, 0) cLoadItemB_2E20(mpUI);
        } else {
            cLoadItemC_2E20* loadState = new (str_cGameLoadState, 0, 0) cLoadItemC_2E20(mpUI);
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
        item = new (str_cGameLoadStateOutLodge, 0, 0) cGameLoadStateOutLodge(mpUI);
        gInLodge = 0;
    } else if (careerPath) {
        item = new (str_cGameLoadStateConquer, 0, 0) cGameLoadStateConquer(mpUI);
        cFECustom_careerStartFlag = 0;
    } else {
        cGameLoadState* loadState = new (str_cGameLoadState, 0, 0) cGameLoadState(mpUI);
        loadState->mpParentModule = this;
        item = loadState;
        cGameLoadScreen_loadTexture_2E20(this, 0);
    }
#endif /* RETAIL_VTABLES */
    cUIStateStack_push(&mpUI->mStateStack, item);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cGameLoadScreen_loadTexture);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cBE_getBE();
int cBENewPlayerInterface_getPlayerCharID(void* self, int idx) __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");
#include "bx/bigfile.h"
void cMemMan_free(void*);
extern "C" int cBENewRaceInterface_getLocationID(void* self);
extern "C" char* FILE_loadpackz(const char* name, int flags);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_data_ui_charpic_big[];
extern char str_pct_spct_s_ssh[];
extern char str_CharaPics[];
extern char str_data_ui_courspic_big[];
extern char str_coursePics[];
extern char str_pct_s_ssh[];
extern char* cFELoadScreen_riderNameTable[];
extern char* str_at_plus_J[];
extern int cFELoadScreen_smallFlatSuffix;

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
    void* plr = cBE_getInterface_Fv(cBE_getBE(), 1);
    void* fe = cBE_getInterface_Fv(cBE_getBE(), 0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        cBigFile bf(str_data_ui_charpic_big, 0x100);
        int* slot = (int*)(&mTexID[0]);
        for (int i = 0; i < 2; i++) {
            sprintf(name, str_pct_spct_s_ssh, cFELoadScreen_riderNameTable[cBENewPlayerInterface_getPlayerCharID(plr, i != 0)], cFELoadScreen_smallFlatSuffix);
            char* data = FILE_loadpackz(name, 0x3000100);
            *slot = loadTex_3048(data, str_CharaPics);
            if (data != 0)
                cMemMan_free(data);
            slot++;
        }
    } else {
        cBigFile bf(str_data_ui_courspic_big, 0x100);
        signed char n = cBENewRaceInterface_getLocationID(fe);
        if (n > 16)
            n = 0;
        sprintf(name, str_pct_s_ssh, str_at_plus_J[n]);
        char* data = FILE_loadpackz(name, 0x3000100);
        mTexID[0] = loadTex_3048(data, str_coursePics);
        if (data != 0)
            cMemMan_free(data);
    }
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cGameLoadScreen_gainFocus);
#ifdef SKIP_ASM
extern int cDepthFog_m_Enable;
extern "C" void cGraphicsMan_UploadTextures(void* g);
extern "C" void cSSXApp_startGameLoad(void* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_StartLoadingLoop(void* snd);


/**
 * Starts the game load screen: uploads textures, starts the game load, turns off depth fog and clears to black.
 *
 * Calls cGraphicsMan_UploadTextures and cSSXApp_startGameLoad(SSXApp), clears cDepthFog_m_Enable, sets the clear colour
 * (0, 0, 0) (SetScreenClearColour, slot 15) and calls cSSXAudio_StartLoadingLoop on the audio (cAudioInterface_bxAudio). GainFocus slot
 * (+0x2C) of cGameLoadScreen_vtbl.
 */
void cGameLoadScreen::gainFocus()
{
    cGraphicsMan_UploadTextures(GrMan);
    cSSXApp_startGameLoad(SSXApp);
    // Storing through a pointer keeps the store ahead of the reload of GrMan.
    int* fogEnable = &cDepthFog_m_Enable;
    *fogEnable = 0;
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    cSSXAudio_StartLoadingLoop(cAudioInterface_bxAudio());
}
#endif

extern "C" void* cLoadScreen_loseFocus(void* self);

//100%
INCLUDE_ASM("main/loadscreens_prestart", cGameLoadScreen_loseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Lets the game load screen lose focus: returns whether cLoadScreen_loseFocus returns non-zero.
 *
 * LoseFocus slot (+0x24) of cGameLoadScreen_vtbl.
 *
 * @return true when cLoadScreen_loseFocus does
 */
bool cGameLoadScreen::loseFocus()
{
    if (PC_HOOK_HANDLED(game_load_hold, this))  // PC: online, held until the race server's go (pc/hub/hubload.cpp)
        return false;
    return (cLoadScreen_loseFocus(this) != 0);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cGameLoadScreen_purge);
#ifdef SKIP_ASM
extern "C" void cGraphicsMan_PurgeTextures(void* world);
extern "C" cSSXAudio* cAudioInterface_bxAudio(void);
extern "C" void cSSXAudio_StopLoadingLoop(void* self, float v);

/**
 * Purges the game load screen: flushes the renderer, destroys the UI engine, removes its two textures and purges
 * textures.
 *
 * Calls GrMan's FlushRenderer (slot 19), deletes the UI engine mpUI when set (the pointer is not cleared), removes each
 * non-zero texture id of the pair at +0x10 (RemoveTexture, slot 50), calls cGraphicsMan_PurgeTextures and
 * cSSXAudio_StopLoadingLoop(audio, 1.0) on the audio (cAudioInterface_bxAudio). Purge slot (+0x1C) of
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
    cGraphicsMan_PurgeTextures(GrMan);
    cSSXAudio_StopLoadingLoop(cAudioInterface_bxAudio(), 1.0f);
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cGameLoadScreen_render);
#ifdef SKIP_ASM
extern "C" void cUIEngine_render2D(void* obj);

/**
 * Renders the game load screen once the renderer is ready: the UI engine unless the fade covers the screen, then the
 * frame.
 *
 * Same body as cStartScreen_render (IsRenderReady, cFadeScreen_drawFade, cUIEngine_render2D on +0xC, DrawFrame). Render slot (+0x3C) of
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
            cUIEngine_render2D(mpUI);
    }
    GrMan->DrawFrame();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/loadscreens_prestart", cGameLoadScreen_update);
#ifdef SKIP_ASM
extern "C" void cUIEngine_update(void*);

/**
 * Updates the game load screen: updates the UI engine (cUIEngine_update on +0xC), then runs the load-screen update
 * (cLoadScreen_update).
 *
 * Update slot (+0x34) of cGameLoadScreen_vtbl.
 */
void cGameLoadScreen::update()
{
    cUIEngine_update(mpUI);
    cLoadScreen::update();
}
#endif

