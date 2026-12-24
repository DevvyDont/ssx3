#include "common.h"
#include "pc_hook.h"
#include "movie/movieplayer.h"
#include "bx/math3d.h"
#include "fe/festatetransition.h"
#include "fe/feinput.h"
#include "vtable.h"
#include "be/beintoption.h"
#include "sound/ssxaudio.h"
#include "bx/appman.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/fereal.h"
#include "fe/fecustom.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "online/lobbyman.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "render/graphicsman.h"
#include "render/playerlights.h"
#include "animation/animdatabase.h"
#include "animation/adfdatasource.h"
#include "fe/festatebigradio.h"     // cFEStateRequestLine (its size: the host's holds 128 songs)
#include "animation/gameanimmap.h"
#include "be/be.h"
#include "be/beintbolt.h"
#include "be/beintnetwork.h"
#include "fe/feasyncmanager.h"
#include "fe/feboltfilemanager.h"
#include "fe/festatetitle.h"
#include "input/input.h"
#include "online/voipman.h"
#include "util/locale.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "main/crowdman2d.h"
#include "sound/audiointerface.h"
#include "visualfx/visualeffectsman.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatebonusmaterial.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecareerstats.h"
#include "fe/festatecharselect.h"
#include "fe/festatecharsetup.h"
#include "fe/festatecredits.h"
#include "fe/festateload.h"
#include "fe/festatelodge.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatemainmenu.h"
#include "fe/festatemountainroom.h"
#include "fe/festatempcircuit.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetssxworld.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festateoptions.h"
#include "fe/festateoptionsgame.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionssound.h"
#include "fe/festatepeakroom.h"
#include "fe/festateprofile.h"
#include "fe/festaterelogin.h"
#include "fe/festaterewards.h"
#include "fe/festaterewardsroom.h"
#include "fe/festateriderbio.h"
#include "fe/festateruleselect.h"
#include "fe/festatetrophyroom.h"
#include "fe/festateubertrick.h"

#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self, void* owner);
extern "C" cUIState* cFEStateLodge_cFEStateLodge(void* self, void* owner);
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_cRealFE);
#ifdef SKIP_ASM
/**
 * Constructs the front-end module.
 *
 * Runs cFE_cFE, stores cRealFE_vtbl, constructs the connection managers mConnMan and mGameConnMan (their constructors,
 * as members) and clears the movie player, its skippable flag and the render wait count.
 */
cRealFE::cRealFE()
{
    mpMoviePlayer = 0;
    mMovieSkippable = 0;
    mWaitRenderNum = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fereal", _$_7cRealFE);
#ifdef SKIP_ASM
/**
 * Destroys the front-end module.
 *
 * Restores cRealFE_vtbl; the members mGameConnMan and mConnMan are destroyed in that order (flags 2: destroy without
 * freeing), then the base-class destructor ~cFE runs with the destructor flags, which frees the object when bit 0 is
 * set.
 *
 * @param flags  the destructor flags (bit 0: free the memory)
 */
cRealFE::~cRealFE()
{
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_gainFocus);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" void* MEM_fill(void* p, int c, int n);
extern "C" void cFEFlowState_setNumStates(void* flow, int n);

// A tRGB built from its three components (the clear colour passed to SetScreenClearColour).
struct tRGBInit : tRGB {
    tRGBInit(float r, float g, float b) { R = r; G = g; B = b; }
};
typedef void tClearColourFn(void*, const tRGB&);

/**
 * Prepares the front end when it gains focus and pushes its first states.
 *
 * If gWeHaveToClearTheBackEnd is set, it resets back-end entries 0-2 (cBE_newProfile), zeroes the 0x20 bytes at
 * cBERules_mRules and clears the flag. It then clears mMovieSkippable and mWaitRenderNum, sets back-end state 0
 * (cBE_setState()), uploads the textures (cGraphicsMan_UploadTextures()), calls cFELocale_unloadOV on the front-end
 * locale, turns off depth fog, screen tint and light glow, sets the graphics manager's clear colour to black
 * (SetScreenClearColour, slot 15, with (0, 0, 0)), gives the front-end flow state gFlowState 86 states and finally
 * calls its own virtual slot 8 (cRealFE_loadStartState()).
 */
void cRealFE::gainFocus()
{
    cPS2GraphicsMan* graphicsMan;
    sVEntry<tClearColourFn>* vt;
    if (gWeHaveToClearTheBackEnd != 0) {
        cBE::getBE()->newProfile(0);
        cBE::getBE()->newProfile(1);
        cBE::getBE()->newProfile(2);
        MEM_fill(((char*)&cBERules_mRules), 0, 0x20);
        gWeHaveToClearTheBackEnd = 0;
    }
    mMovieSkippable = 0;
    mWaitRenderNum = 0;
    cBE::setState(0);
    GrMan->UploadTextures();
    SSXApp->FELocale->unloadOV();
    cDepthFog::m_Enable = 0;
    cScreenTint::m_Enable = 0;
    cLightGlow::m_Enable = 0;
#if RETAIL_VTABLES
    // SetScreenClearColour (slot 15) by hand, the vptr and the slot's words read through plain pointers: read as
    // struct members, the compiler moves them (and GrMan's read) above the three stores, which retail does not
    graphicsMan = GrMan;
    void*** vptr = &VPTR_OF(cGraphicsMan, graphicsMan);
    vt = (sVEntry<tClearColourFn>*)*vptr;
    short* delta = &vt[15].delta;
    tClearColourFn** fn = &vt[15].fn;
    (*fn)(vthis(graphicsMan, *delta), tRGBInit(0.0f, 0.0f, 0.0f));
#else
    GrMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
#endif /* RETAIL_VTABLES */
    cFEFlowState_setNumStates(&gFlowState, 86);
    loadStartState();
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_load);
#ifdef SKIP_ASM
extern "C" void* cFECustom_cFECustom(cFECustom* self, cUIEngine* owner);
extern "C" void* cFESound_cFESound(cFESound* self);
extern char str_data_ui_fe[];
extern char str_FEUIInput[];
extern char str_FEUICustom[];
extern char str_FEUISound[];
extern char cIrradianceDataBase_TheDataBase[];

struct sStr11_1E80 { char c[11]; };




struct sUI_1E80 {
    void* custom;                   // 0x0
    char pad4[0x4];
    void* f8;                       // 0x8
    void* input;                    // 0xC
    void* f10;                      // 0x10
    void* sound;                    // 0x14
};


static inline void progress_1E80(float t)
{
    cAppMan_TheAppMan->LoadTimer.setnextpercent(t);
}

/**
 * Loads the front end: UI files, character animations, riders, camera, input and sound.
 *
 * Advances the loading bar (20, 50, 75, 99) as it goes. It calls cBEBoltInterface_loadBoltDB and cBEBoltInterface_restoreVisibleFlags on BE
 * interface 9 and cFELocale_loadFE on the front-end locale, calls the graphics manager's slot 44 with 0, loads
 * "data/ui/fe" into the UI engine and the character animations, and calls cFEBoltFileManager_init on +0x1A70 and
 * cFERiderManager_init on the rider manager (+0xB0). The camera gets (0, 0, -195) and (0, 1, 0) and is updated. The
 * engine gets a cFEInput ("FEUIInput"), a cFECustom ("FEUICustom"), a sound object ("FEUISound"), the app's
 * fonts and locale; finally it loads the irradiance database and calls cSSXAudio_FrontEndLoad(cAudioInterface_bxAudio()).
 */
// Front end: loads the UI files, rider data and sound for the front end.
void cRealFE::load()
{
    cAppMan_TheAppMan->LoadTimer.startload(3.5f);
    progress_1E80(20.0f);
    cBEBoltInterface* iface = (cBEBoltInterface*)cBE::getBE()->getInterface(9);
    iface->loadBoltDB();
    iface->restoreVisibleFlags();
    SSXApp->FELocale->loadFE();
    progress_1E80(50.0f);
    {
        cPS2GraphicsMan* g = GrMan;
        g->InitTextures(0);
    }
    cUIEngine* ui = mpUI;
    // Looks like a macro expansion: a local copy of the path plus the load call.
    do {
        sStr11_1E80 path = *(sStr11_1E80*)str_data_ui_fe;
        ui->loadFile(str_data_ui_fe);
    } while (0);
    progress_1E80(75.0f);
    loadCharAnimations();
    ((cFEBoltFileManager*)mBoltFileManager)->init();
    mRiderManager.init();
    cFE* cam = SSXApp->RealFE;
    t4vect pos;
    t4vect turn;
    t4vect scratchVec;
    scratchVec.x = 0.0f;
    scratchVec.y = 0.0f;
    scratchVec.z = -195.0f;
    scratchVec.w = 0.0f;
    pos = scratchVec;
    scratchVec.w = 1.0f;
    scratchVec.x = 0.0f;
    scratchVec.y = 1.0f;
    scratchVec.z = 0.0f;
    turn = scratchVec;
    static_cast<t4vect&>(cam->mCamera.Pose.P) = pos;
    static_cast<t4vect&>(cam->mCamera.Pose.Q) = turn;
    ((cSimpleCamera*)&cam->mCamera)->update();   // through the base: a virtual call, as retail makes it
    progress_1E80(99.0f);
#if RETAIL_VTABLES
    cFEInput* in = (cFEInput*)cMemMan_alloc(0x1C, str_FEUIInput, 0, 0);
    sUI_1E80* ui2 = ((sUI_1E80*)mpUI);
    in->mPadNum = 0;
    VPTR_OF(cUIInput, in) = cFEInput_vtbl;
    in->mpInput = 0;
    in->mbKeyReady = 0;
    in->miVKey = 0;
    in->miAsciiKey = 0;
    ui2->input = ((char*)in);
#else
    cFEInput* in = new (str_FEUIInput, 0, 0) cFEInput;
    sUI_1E80* ui2 = ((sUI_1E80*)mpUI);
    ui2->input = in;
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
    ((sUI_1E80*)mpUI)->custom = cFECustom_cFECustom((cFECustom*)cMemMan_alloc(20, str_FEUICustom, 0, 0),
            (cUIEngine*)((sUI_1E80*)mpUI));
#else
    ((sUI_1E80*)mpUI)->custom = new (str_FEUICustom, 0, 0) cFECustom((cUIEngine*)((sUI_1E80*)mpUI));
#endif /* RETAIL_VTABLES */
#if RETAIL_VTABLES
    ((sUI_1E80*)mpUI)->sound = cFESound_cFESound((cFESound*)cMemMan_alloc(8, str_FEUISound, 0, 0));
#else
    ((sUI_1E80*)mpUI)->sound = new (str_FEUISound, 0, 0) cFESound;
#endif /* RETAIL_VTABLES */
    char* g = (char*)SSXApp;
    void* feLocale = *(void**)(g + 0x8C);
    ((sUI_1E80*)mpUI)->f10 = feLocale;
    void* fontInterface = *(void**)(g + 0x88);
    ((sUI_1E80*)mpUI)->f8 = fontInterface;
    ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->Load();
    cAudioInterface_bxAudio()->FrontEndLoad();
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_loseFocus);
#ifdef SKIP_ASM
extern "C" void* cFadeScreen_loseFocus(void* self);
extern "C" void cFEFlowState_purge(void* flow);

/**
 * Lets the front end lose focus once the base fade allows it, stopping any movie that is playing.
 *
 * Returns false while cFadeScreen_loseFocus() still refuses. Otherwise it destroys the movie player at +0xB5AD4 (On
 * Tour mpMoviePlayer; cMoviePlayer::~cMoviePlayer with flags 3) and clears it, clears +0xB5AD8, cRealFE::mMovieList and
 * +0xB5ADC, calls cFEFlowState_purge on the front-end flow state gFlowState and returns true.
 *
 * @return true when focus may move on, false to keep it
 */
bool cRealFE::loseFocus()
{
    if (cFadeScreen_loseFocus(this) == 0) {
        return false;
    }
    void* moviePlayer = mpMoviePlayer;
    if (moviePlayer != 0) {
        delete (cMoviePlayer*)moviePlayer;
        mpMoviePlayer = 0;
    }
    mMovieSkippable = 0;
    cRealFE::mMovieList = 0;
    mWaitRenderNum = 0;
    cFEFlowState_purge(&gFlowState);
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_purge);
#ifdef SKIP_ASM
extern "C" void cRealFE_purgeCharAnimations(cRealFE* self);

/**
 * Unloads the front end: flushes the renderer, then frees the character animations, front-end data and audio.
 *
 * Calls the graphics manager's slot 19 (cGraphicsMan_FlushRenderer) first, then cRealFE_purgeCharAnimations (releases the animation
 * data sources that cRealFE_loadCharAnimations() registered), cFERiderManager_purge on the rider manager (+0xB0),
 * cFEBoltFileManager_purge on +0x1A70 and cIrradianceDataBase_Purge on cIrradianceDataBase_TheDataBase, clears the app's words at +0x7C and +0x80 and finally
 * calls cSSXAudio_FrontEndPurge() on the audio object.
 */
void cRealFE::purge()
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->FlushRenderer();
    purgeCharAnimations();
    mRiderManager.purge();
    ((cFEBoltFileManager*)mBoltFileManager)->purge();
    ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->Purge();
    cSSXApp* st = SSXApp;
    st->RealFE = 0;
    st->DebugFE = 0;
    cAudioInterface_bxAudio()->FrontEndPurge();
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_render);
#ifdef SKIP_ASM
// The retail callers also pass a flag in the next integer register; cSSXAudio::Update does not read it.
extern "C" void cSSXAudio_Update(void* snd, float t, int a1);

struct sFeGs {
    int w0;                         // 0x0
    unsigned int g0 : 2;            // 0x4
    unsigned int g2 : 5;
    unsigned int g7 : 5;
    unsigned int g12 : 8;
    unsigned int g20 : 2;
    unsigned int g22 : 1;
    unsigned int g23 : 2;
    unsigned int g25 : 7;
    unsigned int a0 : 5;            // 0x8
    unsigned int alpha : 5;
    unsigned int a10 : 22;
    int wC;                         // 0xC
    short tex;                      // 0x10
    short pad;

    void setG2(int v) { g2 = v; }
    void setG12(int v) { g12 = v; }
    void setG20(int v) { g20 = v; }
    void setG22(int v) { g22 = v; }
    void setG23(int v) { g23 = v; }
    void setAlpha(int v) { alpha = v; }
};

extern sFeGs sDrawState_s_defaultDrawState;



struct sFeVert {
    float u, v, q, f0C;             // 0x00
    int r, g, b, a;                 // 0x10
    t4Vector pos;                     // 0x20
    sFeVert() {}
};

// A graphics manager's current draw state (cGraphicsMan::m_pCurrentDrawState, the top of its stack) by the unit's
// bit-field view of sDrawState.
static inline sFeGs* feDrawState(cPS2GraphicsMan* graphicsMan) { return (sFeGs*)graphicsMan->m_pCurrentDrawState; }

/**
 * Draws the front end: a black backdrop while a movie is queued, otherwise the 3D scene and the UI.
 *
 * Returns false when the graphics manager's slot 17 (IsRenderReady) says no. Counts +0xB5ADC down. If
 * cFadeScreen_drawFade (the base fade) returns non-zero, or a movie player exists (+0xB5AD4; drawn with
 * cMoviePlayer_asyncRender), it flips the frame (slot 20) and returns true. While cRealFE::mMovieList is non-zero it
 * draws a full-screen black quad in an orthographic viewport (slot 26) as a 4-vertex tri strip (slot 71). Otherwise it
 * sets the perspective from the camera (+0x10, +0x14, +0x18 to slot 25) and the view matrix (+0x50 to slot 34), draws
 * the scene with a fixed draw state (cUIEngine_render3D on the UI engine at +0xC, cFERiderManager_render on the rider
 * manager at +0xB0), then the UI (cUIEngine_render2D), flips the frame and calls cSSXAudio_Update on the audio object
 * with 0.02.
 *
 * @return true when a frame was drawn, false when the renderer was not ready
 */
bool cRealFE::render()
{
    if (!GrMan->IsRenderReady()) {
        return false;
    }
    if (mWaitRenderNum != 0) {
        mWaitRenderNum -= 1;
    }
    if (drawFade() != 0) {
        GrMan->DrawFrame();
        return true;
    }
    cMoviePlayer* moviePlayer = mpMoviePlayer;
    if (moviePlayer != 0) {
        moviePlayer->asyncRender(0);
        GrMan->DrawFrame();
        return true;
    }
    if (cRealFE::mMovieList != 0) {
        float w = (float)GrMan->GetScreenWidth();
        float hgt = (float)GrMan->GetScreenHeight();
        GrMan->PushViewport();
        GrMan->PushView();
        {
            cPS2GraphicsMan* graphicsMan = GrMan;
            feDrawState(graphicsMan)[1] = feDrawState(graphicsMan)[0];
            graphicsMan->m_pCurrentDrawState++;
        }
        {
            cPS2GraphicsMan* ps2GraphicsMan = GrMan;
            ps2GraphicsMan->SetViewportOrthographic(0.0f, 0.0f, w, hgt, 0.0f, 1.0f, 0, 0);
        }
        {
            cPS2GraphicsMan* ps2GraphicsMan = GrMan;
            ps2GraphicsMan->SetView1(t4mat_Identity);
        }
        feDrawState(GrMan)->setAlpha(9);
        sFeVert verts[4];
        for (int i = 0; i < 4; i++) {
            verts[i].a = 0x80;
            verts[i].r = 0;
            verts[i].g = 0;
            verts[i].b = 0;
            verts[i].q = 1.0f;
        }
        t4Vector corner;
        corner.x = 0.0f;
        corner.y = 0.0f;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[0].pos = corner;
        corner.x = 0.0f;
        corner.y = w;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[1].pos = corner;
        corner.x = 0.0f;
        corner.y = 0.0f;
        corner.z = hgt;
        corner.w = 1.0f;
        verts[2].pos = corner;
        corner.x = 0.0f;
        corner.y = w;
        corner.z = hgt;
        corner.w = 1.0f;
        verts[3].pos = corner;
        *GrMan->m_pCurrentDrawState->m_textureState.m_texid = -1;
        {
            cPS2GraphicsMan* ps2GraphicsMan = GrMan;
            ps2GraphicsMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
        }
        GrMan->PopViewport();
        GrMan->PopView();
        GrMan->m_pCurrentDrawState--;
        GrMan->DrawFrame();
        return true;
    }
    GrMan->PushViewport();
    GrMan->PushView();
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->SetViewportPerspective(mCamera.View, mCamera.Near, mCamera.Far);
    }
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->SetView1(mCamera.CamMat);
    }
    {
        cPS2GraphicsMan* graphicsMan = GrMan;
        feDrawState(graphicsMan)[1] = feDrawState(graphicsMan)[0];
        graphicsMan->m_pCurrentDrawState++;
    }
    *feDrawState(GrMan) = sDrawState_s_defaultDrawState;
    feDrawState(GrMan)->setG22(0);
    feDrawState(GrMan)->setG23(1);
    feDrawState(GrMan)->setG20(3);
    feDrawState(GrMan)->setG12(13);
    feDrawState(GrMan)->setAlpha(21);
    feDrawState(GrMan)->setG2(5);
    mpUI->render3D();
    mRiderManager.render();
    GrMan->m_pCurrentDrawState--;
    GrMan->PopView();
    GrMan->PopViewport();
    mpUI->render2D();
    GrMan->DrawFrame();
    cSSXAudio_Update(cAudioInterface_bxAudio(), 0.02f, 0);
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_update);
#ifdef SKIP_ASM
extern unsigned int cBEOptionInterface_mOption[];


/**
 * Per-frame update of the front end: plays a queued movie, else updates the UI, camera, riders and online managers.
 *
 * Does nothing while +0xB5ADC (a frame counter that cRealFE_render() counts down) is set; then calls
 * cFadeScreen_update(). If there is no movie player (+0xB5AD4) and cRealFE::mMovieList has a bit set, it creates one
 * ("MoviePlayer", 68 bytes) and starts the movie of the lowest set bit (1, 2 or 4; for 4 the file depends on the BE
 * option bits and cSSXAudio_PlayIntroMovieWithDJ), clearing that bit and recording it in cRealFE::currentMovie; bit 4
 * also makes the movie skippable (+0xB5AD8). While a movie plays it runs cMoviePlayer_asyncUpdate() and, when
 * skippable, ends it on a press of input 0x70 or 122 on either pad; when it ends the player is destroyed, +0xB5ADC is
 * set to 1 and, if no movie is left, cMusicSys_ResumeSong is called on the audio object (+0x118). Without a movie it
 * updates the UI engine (+0xC, cUIEngine_update; or sets +0x8 when SSXApp +0x4 is set), the camera at +0x10 (its
 * virtual slot 3), cFEBoltFileManager_update on +0x1A70, the rider manager (+0xB0, cFERiderManager_update) and the
 * async file manager, and, when EnableOnline is set, the online members at +0xB5AB0 and +0xB5ABC and the lobby manager.
 */
void cRealFE::update()
{
    if (mWaitRenderNum != 0) return;
    cFadeScreen::update();
    if (mpMoviePlayer == 0) {
        if (cRealFE::mMovieList != 0) {
            mpMoviePlayer = new ("MoviePlayer", 0x100, 0) cMoviePlayer;
            cAudioInterface_bxAudio()->PauseSong();
            tMoviePlayOptions info;
            info.SetDefaults();
            int movieBits = cRealFE::mMovieList;
            mMovieSkippable = 0;
            if (movieBits & 1) {
                (*(int*)&info.sVideoFileName) = cRealFE::eaBigMovieFile[0];
                cRealFE::mMovieList = movieBits & 0xFFFFFFFE;
                cRealFE::currentMovie = 1;
            } else if (movieBits & 2) {
                (*(int*)&info.sVideoFileName) = cRealFE::thxMovieFile[0];
                cRealFE::mMovieList = movieBits & 0xFFFFFFFD;
                cRealFE::currentMovie = 2;
            } else if (movieBits & 4) {
                cBE::getBE()->getInterface(4);
                if (((cBEOptionInterface_mOption[0] >> 22) & 7) == 0
                    && cAudioInterface_bxAudio()->PlayIntroMovieWithDJ() != 0) {
                    (*(int*)&info.sAudioFileName) = cRealFE::introDJAudioFile;
                    (*(int*)&info.sVideoFileName) = cRealFE::introDJMovieFile[0];
                } else {
                    (*(int*)&info.sAudioFileName) = cRealFE::introAudioFile;
                    (*(int*)&info.sVideoFileName) = cRealFE::introMovieFile[0];
                }
                cRealFE::mMovieList &= 0xFFFFFFFB;
                cRealFE::currentMovie = 4;
                mMovieSkippable = 1;
            }
            info.bSoundOn = 1;
            mpMoviePlayer->init(info);
            mpMoviePlayer->asyncPlay();
        }
        if (mpMoviePlayer == 0) goto noh;
    }
    {
    int done = *(int*)mpMoviePlayer;
    if (done == 0) {
        mpMoviePlayer->asyncUpdate();
        if (mMovieSkippable != 0) {
            for (int i = 0; i < 2; i++) {
                void** input = (void**)SSXApp->Inputs[i];
                int ok = *input != 0 && **(int**)input != 0;
                if (ok) {
                    if (((cInput*)input)->getState(0x70) != 0 || ((cInput*)input)->getState(122) != 0) {
                        done = 1;
                        goto out;
                    }
                }
            }
        }
    out:
        if (done == 0) return;
    }
    delete mpMoviePlayer;
    int movieBits = cRealFE::mMovieList;
    mWaitRenderNum = 1;
    mpMoviePlayer = 0;
    mMovieSkippable = 0;
    if (movieBits == 0) {
        cAudioInterface_bxAudio()->ResumeSong();
    }
    return;
    }
noh:
        if ((int)SSXApp->LoadingModule == 0) {
            mpUI->update();
        } else {
            IsEnding = 1;
        }
        ((cSimpleCamera*)&mCamera)->update();   // through the base: a virtual call, as retail makes it
        ((cFEBoltFileManager*)mBoltFileManager)->update();
        mRiderManager.update();
        if ((void*)SSXApp->mFEAsyncManager != 0) {
            SSXApp->mFEAsyncManager->Update();
        }
        if (EnableOnline != 0) {
            mConnMan.update();
            mGameConnMan.update();
            if (LobbyMan_mLobbyMan != 0) {
                LobbyMan_mLobbyMan->update();
            }
        }
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_loadCharAnimations);
#ifdef SKIP_ASM
extern "C" void FILESYS_addbigsync(char* name, int a1, int a2, void* out);
extern "C" void FILESYS_delbigsync(void* handle, int arg);
// PORT: cGameAnimMap_testResolve__Fv is called with the map in $a0; bind the 1-arg form to that symbol.
void cGameAnimMap_testResolve_p(void* map) __asm__("cGameAnimMap_testResolve__Fv");
struct sAnimTableK1A2B00 {
    void* anims[1];
};
extern sAnimTableK1A2B00* cAnimDataBase_TheAnimDataBase_K1A2B00 __asm__("cAnimDataBase_TheAnimDataBase");

/**
 * Loads the front end's character animation data from "data/char/anm.big" into the game animation map.
 *
 * Opens the big file, creates one "AdfDataSourceFE" data source from cRealFE::charAnimFiles[0], stores it in the
 * animation table cAnimDataBase_TheAnimDataBase and registers it in the map cGameAnimMap::TheGameAnimMap
 * (cGameAnimMap_addSource), resolves the map and closes the file.
 */
void cRealFE::loadCharAnimations()
{
    void* handle;
    int i;
    FILESYS_addbigsync("data/char/anm.big", 0, 100, &handle);
    for (i = 0; i < 1; i++) {
        cAdfDataSource* anim = new ("AdfDataSourceFE", 0, 0) cAdfDataSource(cRealFE::charAnimFiles[i]);
        cAnimDataBase_TheAnimDataBase_K1A2B00->anims[(unsigned char)i] = anim;
        cGameAnimMap::TheGameAnimMap->addSource(i, anim);
    }
    cGameAnimMap_testResolve_p(cGameAnimMap::TheGameAnimMap);
    FILESYS_delbigsync(handle, 100);
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_purgeCharAnimations);
#ifdef SKIP_ASM
extern "C" void _$_14cAdfDataSource(void* a, int b);

/**
 * Releases the front end's character animation data loaded by cRealFE_loadCharAnimations.
 *
 * For its one animation slot: when cAnimDataBase_TheAnimDataBase holds data, removes it from
 * cGameAnimMap::TheGameAnimMap (cGameAnimMap_remSource), clears the slot, calls cAnimDataBase_purgeChanCache on the
 * table and destroys the data (cAdfDataSource::~cAdfDataSource with 3).
 */
void cRealFE::purgeCharAnimations()
{
    int i;
    for (i = 0; i < 1; i++) {
        unsigned char idx = i;
        cAdfDataSource* animData = cAnimDataBase_TheAnimDataBase->DataSources[idx];
        if (animData != 0) {
            cGameAnimMap::TheGameAnimMap->remSource(animData);
            cAnimDataBase* tbl = cAnimDataBase_TheAnimDataBase;
            tbl->DataSources[idx] = 0;
            tbl->purgeChanCache();
            _$_14cAdfDataSource(animData, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fereal", cRealFE_loadStartState);
#ifdef SKIP_ASM
extern "C" cUIState* cFEStateRelogin_cFEStateRelogin(void* self, void* owner);

/**
 * Pushes the front end's first states: the background, then the title, lodge or online relogin screen.
 *
 * The cFEStateBackground is created and pushed first. cRealFE::mStartState (why the front end was entered) then picks:
 * 0 the title screen (gInLodge = 0), 0x27 the lodge (gInLodge = 1), 0x34 cFEStateRelogin after restoring
 * the online session (comm system, lobby manager, the network character profile, BE state calls). The last
 * two reset cRealFE::mStartState to 0.
 */
void cRealFE::loadStartState()
{
#if RETAIL_VTABLES
    cFEStateBackground* backState =
        (cFEStateBackground*)operator new(sizeof(cFEStateBackground), "cFEStateBackground", 0, 0);
    cUIState_cUIState(backState, (char*)mpUI);
    (VPTR_OF(cListNode, backState)) = (void **)((sVEntry<void(void*)>*)cFEStateBackground_vtbl);
#else
    cFEStateBackground* backState = new ("cFEStateBackground", 0, 0) cFEStateBackground(mpUI);
#endif /* RETAIL_VTABLES */
    backState->onCreateScreen();
    mpUI->mStateStack.pushExplicit(backState);
    switch (cRealFE::mStartState) {
    case 0: {
        gInLodge = 0;
        if (PC_HOOK_HANDLED(track_packs_return, mpUI)) // PC: after a Track Packs free ride, Track Packs (pc/fe)
            break;
        if (PC_HOOK_HANDLED(hub_return, mpUI)) // PC: after an online hub race, the hub (pc/hub/hubrace.cpp)
            break;
        void* st = (cUIState*)((cFEStateTitle*)cMemMan_alloc(76, "cFEStateTitle", 0, 0))->cFEStateTitle1(mpUI);
        mpUI->mStateStack.push((cUIState*)st);
        break;
    }
    case 39: {
        gInLodge = 1;
#if RETAIL_VTABLES
        void* st = cFEStateLodge_cFEStateLodge(cMemMan_alloc(88, "cFEStateLodge", 0, 0), (char*)mpUI);
#else
        void* st = new ("cFEStateLodge", 0, 0) cFEStateLodge(mpUI);
#endif /* RETAIL_VTABLES */
        mpUI->mStateStack.push((cUIState*)st);
        cRealFE::mStartState = 0;
        break;
    }
    case 52: {
        gInLodge = 0;
#if RETAIL_VTABLES
        void* st = cFEStateRelogin_cFEStateRelogin(cMemMan_alloc(1748, "cFEStateRelogin", 0, 0), (char*)mpUI);
#else
        void* st = new ("cFEStateRelogin", 0, 0) cFEStateRelogin(mpUI);
#endif /* RETAIL_VTABLES */
        mpUI->mStateStack.push((cUIState*)st);
        cCommSystem_mCommSystem->closeChannel(cGameComm_mGameComm->mChannel);
        ((cVoipMan*)VoipMan)->turnVoiceOff();
        ((cVoipMan*)VoipMan)->disconnect();
        LobbyMan_mLobbyMan->connect(1);
        ((cBENetworkInterface*)SSXApp->BE->getInterface(7))->restoreCharProfile(0);
        cBE::getBE()->newProfile(1);
        cBE::getBE()->newProfile(2);
        cRealFE::mStartState = 0;
        break;
    }
    }
}
#endif
