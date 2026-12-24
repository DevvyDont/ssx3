#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "be/beinterface.h"
#include "fe/feinput.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ealib/shape.h"
#include "main/gamemode.h"
#include "sound/ssxaudio.h"
#include "main/gameviewman.h"
#include "ui/uiengine.h"
#include "main/loadscreens.h"
#include "main/gamestate.h"
#include "replay/frameptr.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/playerlights.h"
#include "camera/camera.h"
#include "scripter/nislist.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "units.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "camera/race/racecontroller.h"
#include "fe/bxloadindicator.h"
#include "replay/replay.h"
#include "wscript/wscriptman.h"

//100%
INCLUDE_ASM("fe/festateloadscreen", cFELoadScreen_load);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cUIState_cUIState(void* self, void* engine);
extern "C" void cFELoadScreen_loadTexture(cFELoadScreen* self, int type);
extern int cRealFE_mStartState;
extern void* cFEInput_vtbl[];
extern void* cFELoadStateInLodge_vtbl[];
extern void* cFELoadHintState_vtbl[];
extern void* cFELoadState_vtbl[];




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

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

/**
 * Loads the loading screen's UI and pushes the right loading state.
 *
 * Calls the graphics manager's slot 44 with 0x100, creates a UI engine loaded from "data/ui/fl" with the
 * app's fonts and locale and a cFEInput, then pushes cFELoadStateInLodge when cRealFE_mStartState is 0x27 (going to
 * the lodge), cFELoadHintState when results are not locked or the game path is 0, else cFELoadState; the last
 * two get this screen as parent and a texture (cFELoadScreen_loadTexture with 1 or 2). SplashTexID (+0x18) becomes -1.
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
    if (cRealFE_mStartState == 39) {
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
INCLUDE_ASM("fe/festateloadscreen", cFELoadScreen_loadTexture);
#ifdef SKIP_ASM
#include "bx/bigfile.h"
#include "replay/bxreplayframe.h"
void cMemMan_free(void*);
extern "C" char* FILE_loadpackz(const char* name, int flags);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char* cFELoadScreen_riderNameTable[];
extern int cFELoadScreen_flatSuffix;
extern int cFELoadScreen_smallFlatSuffix;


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
 * otherwise, else the first human rider's character (cBENewPlayerInterface_getRiderCharID()). Type 2, only when the
 * game path (newRace.cGamePath) is 2 (online), loads players 0 and 1's characters
 * (cBENewPlayerInterface_getPlayerCharID()) into +0x10 and +0x14. Each file is "%s%s.ssh" of the character's name
 * cFELoadScreen_riderNameTable[id] and a suffix (cFELoadScreen_flatSuffix, "_flat", for type 1; cFELoadScreen_smallFlatSuffix for type 2), loaded with FILE_loadpackz()
 * and uploaded through the graphics manager's slot 46 (cPS2GraphicsMan_AddTexture) as "CharaPics"; the file buffer is then freed.
 * cFELoadScreen_load() calls it with 1 or 2 depending on the screen it pushes.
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
                sprintf(name, fmt, cFELoadScreen_riderNameTable[plr->getRiderCharID(0)], cFELoadScreen_flatSuffix);
            } else {
                sprintf(name, fmt, cFELoadScreen_riderNameTable[plr->getRiderCharID(1)], cFELoadScreen_flatSuffix);
            }
        } else {
            sprintf(name, fmt, cFELoadScreen_riderNameTable[plr->getRiderCharID(plr->getHumanRider(false))],
                    cFELoadScreen_flatSuffix);
        }
        char* data = FILE_loadpackz(name, 0x3000100);
        mTexID[0] = loadTex_3640(data, "CharaPics");
        if (data != 0)
            cMemMan_free(data);
    } else if (type == 2 && cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        int* slot = (int*)(&mTexID[0]);
        for (int i = 0; i < 2; i++) {
            sprintf(name, "|%s%s.ssh", cFELoadScreen_riderNameTable[plr->getPlayerCharID(i)],
                    cFELoadScreen_smallFlatSuffix);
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
INCLUDE_ASM("fe/festateloadscreen", cFELoadScreen_gainFocus);
#ifdef SKIP_ASM
extern int cDepthFog_m_Enable;
extern "C" cSSXAudio* cAudioInterface_bxAudio();

// A tRGB built from its three components (the clear colour passed to SetScreenClearColour).
struct tRGBInit : tRGB {
    tRGBInit(float r, float g, float b) { R = r; G = g; B = b; }
};

/**
 * Starts loading the front end when the load screen gains focus.
 *
 * Uploads the textures (cGraphicsMan_UploadTextures()), starts the front-end load (cSSXApp_startFELoad()), turns depth
 * fog off, sets the graphics manager's clear colour to black (slot 15 with (0, 0, 0)) and calls cSSXAudio_StartLoadingLoop on the
 * audio object. The object itself is not used, so the C takes no arguments.
 */
void cFELoadScreen::gainFocus()
{
    GrMan->UploadTextures();
    SSXApp->startFELoad();
    // Storing through a pointer keeps the store ahead of the reload of GrMan.
    int* fogEnable = &cDepthFog_m_Enable;
    *fogEnable = 0;
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->SetScreenClearColour(tRGBInit(0.0f, 0.0f, 0.0f));
    cAudioInterface_bxAudio()->StartLoadingLoop();
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cFELoadScreen_purge);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();

/**
 * Unloads the front-end load screen's textures and UI object.
 *
 * Flushes the renderer (graphics manager slot 19), removes SplashTexID when it is >= 0 (slot 50, RemoveTexture),
 * deletes the UI engine mpUI, removes the two mTexID ids when non-zero, purges the textures
 * (cGraphicsMan_PurgeTextures()) and calls cSSXAudio_StopLoadingLoop on the audio object with 1.0.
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
    cAudioInterface_bxAudio()->StopLoadingLoop(1.0f);
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cFELoadScreen_render);
#ifdef SKIP_ASM


/**
 * Draws the front-end load screen.
 *
 * Returns 0 when the graphics manager's slot 17 (IsRenderReady) says no. Unless cFadeScreen_drawFade (the base fade) draws
 * this frame, the UI object at +0xC is drawn (cUIEngine_render2D); then the frame is flipped (slot 20) and 1 returned.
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
INCLUDE_ASM("fe/festateloadscreen", cFELoadScreen_update);
#ifdef SKIP_ASM

/**
 * Per-frame update of the front-end load screen: updates its UI object (+0xC, cUIEngine_update), then runs the base
 * update cLoadScreen_update (which calls cFadeScreen_update()).
 */
void cFELoadScreen::update()
{
    mpUI->update();
    cLoadScreen::update();
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGameState_gotoNextState);
#ifdef SKIP_ASM
extern cGame* cGameState_mpGame;

/**
 * Switches the game to the state's next state (mNextState) with its startup flag, when one is set.
 */
void cGameState::gotoNextState()
{
    int nextState = mNextState;
    if (nextState != 0) {
        cGameState_mpGame->setState(nextState, mStartupFlag, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGameState_preloadNextState);
#ifdef SKIP_ASM
/**
 * Asks the game to preload a game-flow state: calls cGame_setPreloadState() on cGameState_mpGame.
 *
 * @param state  the game-flow state (eGFState)
 */
void cGameState::preloadNextState(int state)
{
    mpGame->setPreloadState(state);
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGameState_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the base game-state data into a replay frame: the state's first word.
 *
 * Writes 4 bytes from this state (mNextState, +0x0) through the stream's virtual slot 1 (write). Every game-flow
 * state's own writeToReplayFrame calls this (cGFEndState_writeToReplayFrame__FPv, cGFGateState_writeToReplayFrame__FPv,
 * ...).
 *
 * @param obj  the replay frame stream (On Tour cReplayFramePtr)
 * @return the stream write's result, passed through (On Tour's writeToReplayFrame returns nothing)
 */
void cGameState::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)&mNextState, 4);
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGameState_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the base game-state data from a replay frame: the state's first word.
 *
 * Reads 4 bytes into this state (mNextState, +0x0) through the stream's virtual slot 2 (read); the mirror of
 * cGameState_writeToReplayFrame.
 *
 * @param obj  the replay frame stream (On Tour cReplayFramePtr)
 * @return the stream read's result, passed through (On Tour's readFromReplayFrame returns nothing)
 */
void cGameState::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)&mNextState, 4);
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFEndState_gainFocus);
#ifdef SKIP_ASM
extern cGame* cGameState_mpGame;

/**
 * Switches the game to game-flow state 10 at its next state update: cGame_setState(cGameState_mpGame, 10, 0, 0).
 *
 * It is the gainFocus slot of vtable cGFEndState_vtbl, the game-flow state cGFEndState_cGFEndState constructs (mNextState 8).
 */
void cGFEndState::gainFocus(int)
{
    cGameState_mpGame->setState(10, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFEndState_loseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the loseFocus slot of vtable cGFEndState_vtbl.
 */
void cGFEndState::loseFocus()
{
}
#endif

//99.29%
INCLUDE_ASM("fe/festateloadscreen", cGFEndState_writeToReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Saves the end game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("fe/festateloadscreen", cGFEndState_readFromReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Restores the end game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("fe/festateloadscreen", cGFEndWaitState_writeToReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Saves the end-wait game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndWaitState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("fe/festateloadscreen", cGFEndWaitState_readFromReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Restores the end-wait game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndWaitState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFFinishlineState_cGFFinishlineState);
#ifdef SKIP_ASM
/**
 * Constructs the finish-line game-flow state (after the inline cGameState constructor): mNextState kGFSM_PostEvent (the
 * state that follows it), mStartupFlag 0, mSubState 2, mShowEventResultsDelay 0.
 */
cGFFinishlineState::cGFFinishlineState()
{
    mNextState = kGFSM_PostEvent;
    mSubState = 2;
    mStartupFlag = 0;
    mShowEventResultsDelay = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFFinishlineState_gainFocus);
#ifdef SKIP_ASM
extern cGame* cGameState_mpGame;

/**
 * Starts the finish-line state: ends the replay, clears the UI states and NIS list, and starts the 180-frame results
 * delay.
 *
 * Calls cReplay_endReplay() on the game's Replay, cUIStateStack_purgeNormalStates() on the game UI's state stack and
 * cSSXScriptEngine_ResetNISList() for list 0, sets the sub-state (+0x10) to 0 and the delay (+0x14) to 180, shows load
 * indicator bit 4 (cBXLoadIndicator_Show()) and, with a cGameComm_mGameComm, calls cGameComm_stopSyncInput() on it and sets its
 * mAtFinishLine to 1. gainFocus slot of vtable cGFFinishlineState_vtbl.
 */
void cGFFinishlineState::gainFocus(int)
{
    PC_HOOK(net_finish_unpause, cGameState_mpGame); // PC: online, a pause menu open at the end closed (pc/net)
    cGameState_mpGame->Replay->endReplay();
    cGameState_mpGame->UI->mStateStack.purgeNormalStates();
    ScriptEngine->ResetNISList(0);
    mSubState = 0;
    mShowEventResultsDelay = 180;
    SSXApp->Game->LoadIndicator->Show(4);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->stopSyncInput();
        gameComm->mAtFinishLine = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFFinishlineState_update);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
void* cBEAggressionInterface_getThis();
extern "C" void cOVStateManager_triggerFinishOverlay();
// PORT: function-local `static const float` with a dynamic initializer (guard cGFFinishlineState_update_initFlag),
// spelled with splat's globals; the const object's loads are loop-invariant (RTX_UNCHANGING).
extern const float cGFFinishlineState_update_kVelocityStopThresholdCPS;
extern int cGFFinishlineState_update_initFlag;

struct sRace_233CD8 {
    char pad0[0x48];
    signed char mode48;
    signed char flag49;
};

static inline int isMode_233CD8(sRace_233CD8* r, int m)
{
    return r->mode48 == m;
}


/**
 * Runs the finish-line state each frame: counts down the results delay, then plays the end-of-event NIS and moves on
 * when the race says so.
 *
 * When the delay (+0x14) reaches 0 and no replay is running (the Replay's first word is 0 or 10 or more), it calls
 * cOVStateManager_triggerFinishOverlay() and, unless the sub-state (+0x10) is already 2, handleEvent (slot 24) with (0, 0) on the "finishov"
 * UI state. Sub-state 0: unless cGameModeMan::bDidNotFinish[0] is set, waits while any player's getVelocity()
 * is longer than 277.78 (a function-local static float); also waits while the race mode is not 4 and the game
 * mode manager has +0x98 set and +0x9C clear. Then it builds and readies NIS list 0 with the end-event sequence
 * (cSSXScriptEngine_AppendEndEventSequence()), sets mNextState (+0x0) to 12 when the list is not empty, calls
 * cBEAggressionInterface_regressAggression() on the aggression interface in race mode 0, and moves to sub-state 1. Sub-state 1: once the NIS list
 * is no longer playing (state 1), calls "finishov"'s handleEvent with (1, 0), hides load indicator bit 4 and moves to
 * 2. Sub-state 2: calls cGameState_gotoNextState() when the race's mode (+0x48) is 4 and its +0x49 flag is clear.
 * update slot of vtable cGFFinishlineState_vtbl.
 */
void cGFFinishlineState::update()
{
    cBE::getBE()->getInterface(0);
    if (mShowEventResultsDelay != 0) {
        if (--mShowEventResultsDelay == 0) {
            int n = *(int*)SSXApp->Game->Replay;
            int ok = n != 0 && n < 10;
            if (!ok) {
                cOVStateManager_triggerFinishOverlay();
                if (mSubState != 2) {
                    cUIState* finishOverlay = (cUIState*)SSXApp->Game->UI->mStateStack.findState(
                            GetHashValue32("finishov"));
                    if (finishOverlay != 0) {
                        finishOverlay->handleEvent(0, 0);
                    }
                }
            }
        }
    }
    int state = mSubState;
    switch (state) {
    case 0: {
        cSSXApp* ssxApp = SSXApp;
        cGameModeMan* x = ssxApp->GameModeMan;
        cAI* gameAI = ssxApp->Game->AI;
        int cnt = gameAI->NumberOfPlayersAllocated;
        if (cGameModeMan::bDidNotFinish[0] == 0) {
            for (int i = 0; i < cnt; i++) {
                if (cGFFinishlineState_update_initFlag == 0) {
                    *(float*)&cGFFinishlineState_update_kVelocityStopThresholdCPS = kph2cps(10.0f);
                    cGFFinishlineState_update_initFlag = 1;
                }
                if (PC_HOOK_HANDLED(net_leaver_coasts, i)) // PC: online, a gone player's rider (pc/net/leaver.cpp)
                    continue;
                if (cGFFinishlineState_update_kVelocityStopThresholdCPS <
                    Vec4Length(*gameAI->Players[i]->getVelocity())) {
                    return;
                }
            }
        }
        sRace_233CD8* rc = &(*(sRace_233CD8*)&cBENewRaceInterface_newRace);
        int skip = !isMode_233CD8(rc, 4) && x->bIsLastHeat != 0 && x->bAreResultsLocked == 0;
        if (skip) {
            return;
        }
        ScriptEngine->ResetNISList(0);
        ScriptEngine->AppendEndEventSequence();
        ScriptEngine->ReadyNISList(keNISList_Main);
        if (ScriptEngine->GetNISListLength(keNISList_Main) > 0) {
            mNextState = kGFSM_Podium;
        }
        sRace_233CD8* rc2 = &(*(sRace_233CD8*)&cBENewRaceInterface_newRace);
        if (rc2->mode48 == 0) {
            ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->regressAggression();
        }
        mSubState = 1;
        break;
    }
    case 1: {
        if (ScriptEngine->GetNISListState(keNISList_Main) == 1) {
            break;
        }
        cUIState* finishOverlay = (cUIState*)SSXApp->Game->UI->mStateStack.findState(GetHashValue32("finishov"));
        if (finishOverlay != 0) {
            finishOverlay->handleEvent(1, 0);
        }
        SSXApp->Game->LoadIndicator->Hide(4);
        mSubState = 2;
        break;
    }
    case 2: {
        sRace_233CD8* rc = &(*(sRace_233CD8*)&cBENewRaceInterface_newRace);
        if (rc->flag49 == kGAMEPATH_WORLDCIRCUIT && rc->mode48 == kGAMEMODE_FREERIDE) {
            ((cGameState*)this)->gotoNextState();
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFFinishlineState_loseFocus);
#ifdef SKIP_ASM

/**
 * Leaves the finish-line state: updates every game view's camera, starts NIS list 0 and sets the next state to 7.
 *
 * For each of the game ViewMan's m_uiNumView views calls cChaseCameraController_switchCamera_EndPostRace() on the
 * view camera's ChaseController, sets mSubState to 2, calls cSSXScriptEngine_PlayNISList(ScriptEngine, 0, 1, 0) and
 * cSSXScriptEngine_DisallowNISListSkip(ScriptEngine, 1), and stores mNextState 7. loseFocus slot of vtable
 * cGFFinishlineState_vtbl.
 */
void cGFFinishlineState::loseFocus()
{
    int n = (int)SSXApp->Game->ViewMan->m_uiNumView;
    int i;
    for (i = 0; i < n; i++) {
        cGameViewMan* list = SSXApp->Game->ViewMan;
        cCamera* item = list->PlayerCamera[i];
        item->ChaseController->switchCamera_EndPostRace();
    }
    mSubState = 2;
    ScriptEngine->PlayNISList(keNISList_Main, true, false);
    ScriptEngine->DisallowNISListSkip(1);
    mNextState = 7;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festateloadscreen", cGFFinishlineState_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Finish-line state: saves its replay data.
 *
 * Writes the base game-state part (cGameState_writeToReplayFrame), then the words at +0x10 and +0x14 through the stream's
 * virtual slot 1 (write).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFFinishlineState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mSubState, 4);
    stream->write((const char*)&mShowEventResultsDelay, 4);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festateloadscreen", cGFFinishlineState_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Finish-line state: restores its replay data.
 *
 * Reads the base game-state part (cGameState_readFromReplayFrame), then the words at +0x10 and +0x14 through the stream's
 * virtual slot 2 (read).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFFinishlineState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mSubState, 4);
    stream->read((char*)&mShowEventResultsDelay, 4);
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFEventStartState_cGFEventStartState);
#ifdef SKIP_ASM
/**
 * Constructs the event-start game-flow state (after the inline cGameState constructor): mNextState kGFSM_PreEvent (the
 * state that follows it), mStartupFlag 0, mSubState 4, mPurgeCPURiders 0, mHasTransitionNIS 0, mOverlayDone 0.
 */
cGFEventStartState::cGFEventStartState()
{
    mNextState = kGFSM_PreEvent;
    mSubState = 4;
    mStartupFlag = 0;
    mPurgeCPURiders = 0;
    mHasTransitionNIS = 0;
    mOverlayDone = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFEventStartState_gainFocus);
#ifdef SKIP_ASM
extern cGame* cGameState_mpGame;



static inline int isMode4_2341D0()
{
    return cBENewRaceInterface_newRace.cGameMode == 4;
}

/**
 * Prepares an event start: resets the AI, BE state and replay and copies the game mode's AI riders into the
 * race.
 *
 * Sets the AI state to 3, hides the load indicator, sets BE state 0 and resets the replay. The AI count is the
 * game mode manager's rider total minus its humans; each AI rider from the AI's first index
 * (NumberOfPlayersAllocated) gets the mode's character id and a second per-rider value
 * (cBENewPlayerInterface_setRiderCheatCharID, probably the board), and both interfaces are submitted. Mode 2 queues
 * start sequence 1, mode 1 sequence 0 (not when the race mode byte newRace.cGameMode is 4), mode 0 none. Finally
 * clears mSubState.
 *
 * @param mode  startup flag (On Tour: startupFlag): 0 no start sequence, 1 or 2 as above
 */
void cGFEventStartState::gainFocus(int mode)
{
    int i = 0;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cGameState_mpGame->AI->setAIState(AIS_PreRace);
    SSXApp->Game->LoadIndicator->Hide(0);
    cBE::setState(0);
    cGameModeMan* gm = SSXApp->GameModeMan;
    cGameState_mpGame->Replay->reset();
    int n = gm->iNumberAI - gm->iSimAI;
    int base = cGameState_mpGame->AI->NumberOfPlayersAllocated;
    race->setNumberAI(n);
    {
        race->submit();
    }
    for (; i < n; i++) {
        player->setRiderCharID(i + base, gm->iCharacters[base + i]);
        player->setRiderCheatCharID(i + base, gm->iCheatCharacters[base + i]);
    }
    {
        player->submit();
    }
    switch (mode) {
    case 0:
        break;
    case 2:
        ScriptEngine->ResetNISList(0);
        ScriptEngine->AppendStartSequence(1);
        ScriptEngine->ReadyNISList(keNISList_Main);
        break;
    case 1:
        if (!isMode4_2341D0()) {
            ScriptEngine->ResetNISList(0);
            ScriptEngine->AppendStartSequence(0);
            ScriptEngine->ReadyNISList(keNISList_Main);
        }
        break;
    }
    mSubState = keEventStartSubState_WaitNISTransition;
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFEventStartState_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cGFEventStartState_ReadyEvent(cGFEventStartState* self);
void cAI_resolveRace(void* o) __asm__("cAI_resolveRace__FPv");
extern cGame* cGameState_mpGame;


static inline void* hud_43B0()
{
    return SSXApp->Game->LoadIndicator;
}

/**
 * Steps the event-start state: readies the event, sets up and loads the AI riders, then starts the event.
 *
 * The load indicator shows (and NIS list 0 pauses) until keEventStartSubState_WaitNIS.
 * keEventStartSubState_WaitNISTransition waits for NIS transitions; keEventStartSubState_SetupEvent readies the event,
 * then either prepares to purge the computer riders and actors (kGAMEMODE_FREERIDE, kGAMEMODE_TIMECHALLENGE unless
 * kGAMEEVENT_RIVALTIME, kGAMEMODE_PNTSCHALLENGE unless kGAMEEVENT_RIVALPOINTS) or, on kGAMEPATH_WORLDCIRCUIT,
 * initialises the AI riders (and the actors when no computers are allocated), and sets the rank type;
 * keEventStartSubState_WaitLoading loads riders until the AI is ready; keEventStartSubState_WaitNIS waits for the NIS
 * lists, activates the computers, purges if pending and goes to the next game state (keEventStartSubState_Complete).
 */
// Load screen update: drives the loading state machine (stream start, track setup, wait for load, finish).
void cGFEventStartState::update()
{
    if (mSubState < keEventStartSubState_WaitNIS) {
        ((cBXLoadIndicator*)hud_43B0())->Show(2);
        if (ScriptEngine->GetNISListPlayState(keNISList_Main) == keNISListStatePlay_GoingToNext)
            ScriptEngine->PauseNISList(keNISList_Main, true);
    } else {
        if (ScriptEngine->GetNISListPlayState(keNISList_Main) == keNISListStatePlay_Paused)
            ScriptEngine->PauseNISList(keNISList_Main, false);
        ((cBXLoadIndicator*)hud_43B0())->Hide(2);
    }
    switch (mSubState) {
    case keEventStartSubState_WaitNISTransition:
        if (ScriptEngine->IsActiveNISInTransition() == 0)
            mSubState = keEventStartSubState_SetupEvent;
        break;
    case keEventStartSubState_SetupEvent: {
        cBE::getBE()->getInterface(0);
        ReadyEvent();
        int mode = cBENewRaceInterface_newRace.cGameMode;
        int skip = cBENewRaceInterface_newRace.cGamePath;
        int sub = cBENewRaceInterface_newRace.cGameEvent;
        if (mode == kGAMEMODE_FREERIDE || (mode == kGAMEMODE_TIMECHALLENGE && sub != kGAMEEVENT_RIVALTIME)
            || (mode == kGAMEMODE_PNTSCHALLENGE && sub != kGAMEEVENT_RIVALPOINTS)) {
            cGameState_mpGame->AI->prepareToPurgeComputerRiders();
            cGameState_mpGame->AI->prepareToPurgeComputerActors();
            mPurgeCPURiders = 1;
        } else if (skip == 0) {
            cGameState_mpGame->AI->initAIRiders();
            cAI* aiObj = cGameState_mpGame->AI;
            if (aiObj->NumberOfComputersAllocated == 0) {
                if (mode == kGAMEMODE_RACE)
                    aiObj->initAIActors(0);
                else
                    aiObj->initAIActors(2);
            }
            cGameState_mpGame->AI->ComputerActorsActive = 0;
        }
        cGameState_mpGame->AI->setRaceRankType(AI_RR_None);
        if (mode == kGAMEMODE_TIMECHALLENGE || mode == kGAMEMODE_RACE)
            cGameState_mpGame->AI->setRaceRankType(AI_RR_DistToFinish);
        else if (mode != kGAMEMODE_FREERIDE)
            cGameState_mpGame->AI->setRaceRankType(AI_RR_TotalPoints);
        mSubState = keEventStartSubState_WaitLoading;
        break;
    }
    case keEventStartSubState_WaitLoading:
        if (!cGameState_mpGame->AI->isAILoadedAndReady())
            cGameState_mpGame->AI->loadRiders();
        else
            mSubState = keEventStartSubState_WaitNIS;
        break;
    case keEventStartSubState_WaitNIS: {
        if (ScriptEngine->GetNISListPlayState(keNISList_AuxTransition) != 0)
            break;
        if (cGameState_mpGame->AI->NumberOfActorsAllocated > 0)
            cGameState_mpGame->AI->ComputerActorsActive = 1;
        if (cGameState_mpGame->AI->NumberOfComputersAllocated > 0)
            cGameState_mpGame->AI->ComputerRidersActive = 1;
        if (ScriptEngine->GetNISListState(keNISList_Main) == keNISListState_Ready) {
            ScriptEngine->PlayNISList(keNISList_Main, mHasTransitionNIS == 0, true);
            break;
        }
        int nisState = ScriptEngine->GetNISListPlayState(keNISList_Main);
        int scriptCategory = ScriptEngine->GetNISListScriptCategory(keNISList_Main, 0);
        int busy = nisState && scriptCategory != keSSXScriptCategory_wcracestartframe;
        if (busy)
            break;
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_FREERIDE) {
            cAI_resolveRace(cGameState_mpGame->AI);
            if (cGameState_mpGame->AI->NumberOfComputersAllocated > 0)
                cGameState_mpGame->AI->ComputerRidersActive = 1;
        }
        if (mPurgeCPURiders) {
            if (!cGameState_mpGame->AI->isReadyToPurgeComputerRiders())
                break;
            if (!cGameState_mpGame->AI->isReadyToPurgeComputerActors())
                break;
            cGameState_mpGame->AI->cleanupAfterRace();
            cGameState_mpGame->AI->cleanupActors();
            mPurgeCPURiders = 0;
        }
        mSubState = keEventStartSubState_Complete;
        ((cGameState*)this)->gotoNextState();
        break;
    }
    case keEventStartSubState_Complete:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFEventStartState_loseFocus);
#ifdef SKIP_ASM
void* cBEAggressionInterface_getThis();
extern cGame* cGameState_mpGame;
extern void* cWScriptMan_TheWScriptMan;



static inline int otherSide_234750(char* p)
{
    return *(int*)(p + 0xB0) == 0;
}

/**
 * Starts the event as the event-start state ends: initialises the AI and missions and enters the race state.
 *
 * Resets NIS list 1; game mode 0 initialises the AI riders, other modes cAI_initFreeride() and the replay's race start.
 * Outside mode 4 the AI restarts in AIS_PreRace (cAI::restart) and the computer riders are made active. Sets the rank
 * type, missions (cWScriptMan_setupMissions()), clears ComputerActorsActive, sets AI state 3 and back-end state 1,
 * refreshes the riders' animation, re-clamps aggression on game paths other than 0 and clears mHasTransitionNIS
 * (+0x14). With one view it also deactivates the world view's stream focus for the other side.
 */
void cGFEventStartState::loseFocus()
{
    ScriptEngine->ResetNISList(1);
    cBE::getBE()->getInterface(0);
    cBERaceDB* beRaceDB = &(*(&cBENewRaceInterface_newRace));
    int mode = beRaceDB->cGameMode;
    if (mode == 0) {
        cGameState_mpGame->AI->initAIRiders();
        cGameState_mpGame->AI->resolveRace();
    } else {
        cGameState_mpGame->AI->initFreeride();
        cGameState_mpGame->Replay->startRace();
    }
    if (mode != kGAMEMODE_FREERIDE) {
        cGameState_mpGame->AI->restart(AIS_PreRace);
        cGameState_mpGame->AI->ComputerRidersActive = 1;
    }
    cGameState_mpGame->AI->setRaceRankType(AI_RR_None);
    if (mode == kGAMEMODE_TIMECHALLENGE || mode == kGAMEMODE_RACE)
        cGameState_mpGame->AI->setRaceRankType(AI_RR_DistToFinish);
    else if (mode != kGAMEMODE_FREERIDE)
        cGameState_mpGame->AI->setRaceRankType(AI_RR_TotalPoints);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->purgeMissions();
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->setupMissions();
    cGameState_mpGame->AI->ComputerActorsActive = 0;
    cGameState_mpGame->AI->setAIState(AIS_PreRace);
    cBE::setState(1);
    cGameState_mpGame->AI->updateAnimation();
    cBERaceDB* raceDB = &(*(&cBENewRaceInterface_newRace));
    if (raceDB->cGamePath != 0)
        ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->regressAggression();
    mHasTransitionNIS = 0;
    cGame* game = SSXApp->Game;
    cGameViewMan* x = game->ViewMan;
    if ((int)x->m_uiNumView == 1) {
        cWorldCache* cache = game->World->m_pWorldCache;
        cache->m_WorldView.m_StreamFocus[otherSide_234750((char*)x->PlayerCamera[0])].m_bActive = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateloadscreen", cGFEventStartState_ReadyEvent);
#ifdef SKIP_ASM

static inline int isState00234910(void* e, int s)
{
    return *(int*)((char*)e + 0x550) == s;
}

/**
 * Starts the event's opening NIS lists: plays list 1 and then list 0 when the script engine plays none (keNISList_Num),
 * and records whether a list is playing.
 *
 * Each call is cSSXScriptEngine_PlayNISList(ScriptEngine, list, 1, 1), made only while the engine's +0x550
 * (mPlayingNISList) is keNISList_Num. Then +0x14 is 1 when mPlayingNISList is keNISList_AuxTransition, else 0.
 * cGFEventStartState_update() calls it.
 */
void cGFEventStartState::ReadyEvent()
{
    if (isState00234910(ScriptEngine, keNISList_Num)) {
        ScriptEngine->PlayNISList(keNISList_AuxTransition, true, true);
    }
    if (isState00234910(ScriptEngine, keNISList_Num)) {
        ScriptEngine->PlayNISList(keNISList_Main, true, true);
    }
    mHasTransitionNIS = 0;
    if (ScriptEngine->mPlayingNISList == keNISList_AuxTransition) {
        mHasTransitionNIS = 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festateloadscreen", cGFEventStartState_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Event-start state: saves its replay data.
 *
 * Writes the base game-state part (cGameState_writeToReplayFrame), then the words at +0x10, +0x14, +0x1C and +0x8 through the
 * stream's virtual slot 1 (write).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEventStartState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mPurgeCPURiders, 4);
    stream->write((const char*)&mHasTransitionNIS, 4);
    stream->write((const char*)&mSubState, 4);
    stream->write((const char*)&mOverlayDone, 4);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festateloadscreen", cGFEventStartState_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Event-start state: restores its replay data.
 *
 * Reads the base game-state part (cGameState_readFromReplayFrame), then the words at +0x10, +0x14, +0x1C and +0x8 through the
 * stream's virtual slot 2 (read).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEventStartState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mPurgeCPURiders, 4);
    stream->read((char*)&mHasTransitionNIS, 4);
    stream->read((char*)&mSubState, 4);
    stream->read((char*)&mOverlayDone, 4);
}
#endif

